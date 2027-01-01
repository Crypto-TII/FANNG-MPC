# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
"""Secret indexes and comparisons with distributed point functions (DPFs), for two players with full threshold.

Guide with an example, the limits and the costs: MD-Files/dpf.md."""

from Compiler.exceptions import CompilerError
from Compiler.instructions import EVALDPF, MASKDPF, sums
from Compiler.instructions_base import reset_global_vector_size, set_global_vector_size
from Compiler.library import for_range
from Compiler.program import Program
from Compiler.types import Array, Tape, cint, regint, sint

MAX_BITS = 20  # of one DPF item
MAX_TABLE_BITS = 10  # the runtime keeps all values of an item only up to this size
MASK_BITS = 40  # how much longer the mask is than the number it hides. Not program.security: this one never gets smaller
PRODUCTS = 200000  # in one opening: the runtime can open 600,000 numbers at once


def _only_main_thread(what):
    """ For code with memory at fixed addresses: two threads in the same code would mix their values """
    if Program.prog.curr_tape is not Program.prog.tapes[0]:
        raise CompilerError('dpf_lib: %s works only in the main thread' % what)


def _check_setting(bits):
    """ bits: of the part of the mask that the DPF items make """
    with open('Data/SharingData.txt') as f:
        setting = f.read().split()
    if setting[1] != '0' or setting[4] != '2':  # type of the sharing, number of players
        raise CompilerError('dpf_lib is for two players with full threshold, and Data/SharingData.txt has another sharing')
    if Program.prog.security > MASK_BITS:
        raise CompilerError('dpf_lib: the masks give %d bits of statistical security, not %d' % (MASK_BITS, Program.prog.security))
    need, have = bits + MASK_BITS + 3, Program.prog.P.bit_length()
    if have < need:
        raise CompilerError('dpf_lib: this needs a prime of %d bits, and the one in Data/SharingData.txt has %d' % (need, have))
    Program.prog.curr_tape.require_bit_length(need - 1)


def _open_masked(x, n, d):
    """ Opens x + R for 0 <= x < 2^(n d + 1). Returns it with the bit t of the mask and the handle of its d DPF items. """
    _check_setting(n * d)
    set_global_vector_size(x.size)
    masked, t, handle = sint(), sint(), regint()
    MASKDPF(masked, t, handle, x, n, d)
    opened = masked.reveal()
    reset_global_vector_size()
    return opened, t, handle


def _shift(c, bits):
    while bits > 63:  # the most that one instruction can do
        c, bits = c >> 63, bits - 63
    return c >> bits


def _digit(c, n, b):
    return regint(_shift(c, n * b) & (2 ** n - 1), size=c.size)


def _at(handle, b, c, start, count=1):
    """ 1 where the hidden place of item b is c - start - j mod 2^n, else 0, for j < count """
    res = sint(size=handle.size * count)
    EVALDPF(res, handle, b, c, regint(start, size=handle.size), count)
    return res


def _sint(x, what):
    if not isinstance(x, sint):
        raise CompilerError('dpf_lib: %s must be a sint, not %s' % (what, type(x).__name__))
    return x


def _one_hot(x, n):
    c, _, handle = _open_masked(_sint(x, 'the index') + 2 ** n, n, 1)
    return lambda start, count: _at(handle, 0, _digit(c, n, 0), start, count)


def one_hot(x, n):
    """ A vector of 2^n sint: 1 at place x, else 0. For one x with -2^n < x < 2^n; a negative one counts from the end. """
    if not 1 <= n <= MAX_BITS:
        raise CompilerError('dpf_lib: one_hot is for 1 to %d bits, not %s' % (MAX_BITS, n))
    if _sint(x, 'the index').size != 1:
        raise CompilerError('dpf_lib: one_hot takes one index, not a vector')
    return _one_hot(x, n)(0, 2 ** n)


def _index_bits(length):
    n = max(1, (length - 1).bit_length())
    if length < 1 or n > MAX_BITS:
        raise CompilerError('dpf_lib: a table has 1 to 2^%d places, not %d' % (MAX_BITS, length))
    return n


def _products(x, y):
    """ x[j] * y[j] for two vectors """
    if x.size > PRODUCTS:
        raise CompilerError('dpf_lib: a secret table has at most %d places' % PRODUCTS)
    return x * y


def _sum(x):
    res = sint()
    sums(res, x[0], x.size)
    return res


def _is_array(table, *types):
    return isinstance(table, Array) and table.value_type in types


def _copy(to, array):
    @for_range(len(array))
    def f(j):
        to[j] = array[j]


def _load(array):
    if isinstance(array.address, Tape.Register):  # a vector instruction needs an address that the compiler knows
        _only_main_thread('a table at an address that the compiler does not know')
        known = Array(len(array), array.value_type)
        _copy(known, array)
        array = known
    return array.value_type.load_mem(array.address, size=len(array))


def _store(values, array):
    if isinstance(array.address, Tape.Register):
        known = Array(len(array), array.value_type)
        values.store_in_mem(known.address)
        _copy(array, known)
    else:
        values.store_in_mem(array.address)


def lookup(table, x):
    """ table[x] for a secret x with 0 <= x < len(table).
    table: a list of numbers or an Array of cint (public), or an Array of sint (secret). With a list, x can be a vector. """
    length = len(table)
    n = _index_bits(length)
    _sint(x, 'the index')
    secret = _is_array(table, sint)
    if not secret and not _is_array(table, cint) and not isinstance(table, (list, tuple)):
        raise CompilerError('dpf_lib: a table is a list of numbers, an Array of cint or an Array of sint')
    if x.size > 1:
        if isinstance(table, Array) or n > MAX_TABLE_BITS:
            raise CompilerError('dpf_lib: a vector of indexes needs a list with at most %d numbers' % 2 ** MAX_TABLE_BITS)
        at = _one_hot(x, n)
        res = sint(0, size=x.size)
        for j in range(length):
            res += at(j, 1) * cint(table[j], size=x.size)
        return res
    if isinstance(table, (list, tuple)):
        numbers, table = table, Array(length, cint)
        for j, number in enumerate(numbers):
            table[j] = number
    places = _one_hot(x, n)(0, length)
    values = _load(table)
    return _sum(_products(places, values) if secret else places * values)


def _repeat(v, count):
    """ a vector with count times v """
    copies = Array(count, sint)
    copies[0] = v
    done = 1
    while done < count:
        now = min(done, count - done)
        sint.load_mem(copies.address, size=now).store_in_mem(copies.address + done)
        done += now
    return sint.load_mem(copies.address, size=count)


def write(array, x, v):
    """ array[x] = v for a secret x with 0 <= x < len(array). array: an Array of sint. Every place is written again, so x stays secret. """
    if not _is_array(array, sint):
        raise CompilerError('dpf_lib: write is for an Array of sint')
    _only_main_thread('write')
    length = len(array)
    n = _index_bits(length)
    if _sint(x, 'the index').size != 1:
        raise CompilerError('dpf_lib: write takes one index, not a vector')
    places = _one_hot(x, n)(0, length)
    old = _load(array)
    _store(old + _products(places, _repeat(sint(v), length) - old), array)


def _open_difference(x, y, k, digit):
    if not isinstance(x, sint) and not isinstance(y, sint):
        raise CompilerError('dpf_lib: one of the two numbers must be a sint')
    if not 1 <= digit <= MAX_TABLE_BITS:
        raise CompilerError('dpf_lib: a digit has 1 to %d bits, not %s' % (MAX_TABLE_BITS, digit))
    k = k or Program.prog.bit_length
    d = (k + digit - 1) // digit
    K = d * digit
    c, t, handle = _open_masked(x - y + 2 ** K, digit, d)
    return d, _shift(c, K) & 1, t, handle, [_digit(c, digit, b) for b in range(d)]


def equal(x, y, k=None, digit=4):
    """ 1 if x == y, else 0, for |x - y| < 2^k. k: program.bit_length if not given """
    d, _, _, handle, c = _open_difference(x, y, k, digit)
    eq = [_at(handle, b, c[b], 0) for b in range(d)]
    while len(eq) > 1:
        eq = [eq[i] * eq[i + 1] for i in range(0, len(eq) - 1, 2)] + eq[len(eq) & ~1:]
    return eq[0]


def less_than(x, y, k=None, digit=4):
    """ 1 if x < y, else 0, for |x - y| < 2^k. k: program.bit_length if not given """
    d, top, t, handle, c = _open_difference(x, y, k, digit)
    size = handle.size
    # With r the number that the items hide: for every digit, is c < r, and is c == r. From the lowest digit
    parts = []
    for b in range(d):
        less = sint(0, size=size)
        for j in range(1, 2 ** digit):
            less += _at(handle, b, c[b], -j) * cint(c[b] < 2 ** digit - j, size=size)
        parts.append((less, _at(handle, b, c[b], 0) if b > 0 else None))
    while len(parts) > 1:
        joined = []
        for i in range(0, len(parts) - 1, 2):
            (low, low_eq), (high, high_eq) = parts[i], parts[i + 1]
            joined.append((high + high_eq * low, high_eq * low_eq if i > 0 else None))
        parts = joined + parts[len(parts) & ~1:]
    borrow = parts[0][0]
    # x >= y is top xor t xor borrow
    u = t + borrow - 2 * (t * borrow)
    return 1 - top - u + 2 * (u * top)
