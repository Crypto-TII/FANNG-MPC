# Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.

"""
Permutations of secret arrays and matrices (sint and sfix), see MD-Files/permutation-lib.md.

Shuffle: every element gets a secret random key, a sorting network (Batcher, Knuth's Algorithm M) sorts the
keys, and its secret swap bits move the data.
Secret permutation: shuffle the positions, open them, move in the clear (Hamada et al. 2014, Asharov et al. 2022).
"""

from Compiler.exceptions import CompilerError
from Compiler.library import for_range, get_program, get_tape, if_then, end_if, runtime_error
from Compiler.types import Array, Matrix, MemValue, regint, sfix, sint

# Equal keys in a shuffle, and all its comparisons together: each goes wrong with probability below 2^-SECURITY
SECURITY = 40
# Largest vectors of one step. An opening has at most 600000 values (MD-Files/open-huge-vectors-workaround.md):
# a multiplication opens 2 per element, the widest round of a comparison about 130.
MAX_MULTIPLICATIONS = 2 ** 17
MAX_COMPARISONS = 2 ** 11


def _only_main_thread():
    """ The memory used here has fixed addresses: two threads in the same code would mix their values. """
    if get_program().curr_tape is not get_program().tapes[0]:
        raise CompilerError('permutation_lib works only in the main thread')


def _key_bits(n):
    """ Bits of the keys of n elements, and statistical security of each comparison, so that a whole shuffle has
    SECURITY bits. A compiler error if the prime is too short. """
    bits = SECURITY + 2 * (n - 1).bit_length()
    swaps = sum(layer[4] for layer in _network(n))
    security = max(SECURITY, get_program().security) + swaps.bit_length()
    # the comparison opens a (bits + 1)-bit difference under a mask that is `security` bits longer
    needed = bits + 1 + security + 2
    if get_program().P.bit_length() < needed:
        raise CompilerError('A shuffle of %d elements needs a prime of %d bits or more' % (n, needed))
    return bits, security


def _network(n):
    """ Layers (p, r, d, offset, m): m swaps of (i, i + d), for the first m positions i with i & p == r.
    offset counts the swaps before the layer. """
    layers, offset = [], 0
    top = p = 2 ** ((n - 1).bit_length() - 1) if n > 1 else 0
    while p > 0:
        q, r, d = top, 0, p
        while True:
            m = len([i for i in range(n - d) if i & p == r])
            if m > 0:
                layers.append((p, r, d, offset, m))
                offset += m
            if q == p:
                break
            d, q, r = q - p, q / 2, p
        p /= 2
    return layers


def _shape(data):
    """ Rows and columns of an Array or Matrix; the values are in secret memory from data.address on. """
    if isinstance(data, (Array, Matrix)) and data.value_type in (sint, sfix):
        if not isinstance(data.address, (int, long)):
            raise CompilerError('The place of the data must be known when compiling: '
                                'copy a row that is picked at run time to an Array first')
        return (data.rows, data.columns) if isinstance(data, Matrix) else (data.length, 1)
    raise CompilerError('Expected an Array or a Matrix of sint or sfix')


def _new_like(data):
    if isinstance(data, Matrix):
        return data.value_type.Matrix(data.rows, data.columns)
    return data.value_type.Array(data.length)


def _check_rows(n, data):
    if _shape(data)[0] != n:
        raise CompilerError('Expected %d rows, got %d' % (n, _shape(data)[0]))


def _counter(n):
    """ Memory with 0..n-1 """
    res = regint.Array(n)

    @for_range(n)
    def f(i):
        res[i] = i

    return res


def _pieces(counter, n, size):
    """ 0..n-1 as vectors of at most `size` elements """
    for start in range(0, n, size):
        yield regint.load_mem(counter.address + start, size=min(size, n - start))


def _load(address):
    return sint.load_mem(address, size=len(address))


def _end_block():
    """ Memory accesses stay in order between basic blocks. """
    get_tape().start_new_basicblock(name='permutation')


def _transpose(M):
    n = M.rows
    res = _new_like(M)
    e = regint.load_mem(_counter(n * n).address, size=n * n)
    _load(M.address + (e % n) * n + e / n).store_in_mem(res.address)
    _end_block()
    return res


class Shuffle(object):
    """ A secret uniform order of n elements that no player knows. Every object is a new one; it can move
    several arrays and matrices alike, and move them back. """

    def __init__(self, n):
        _only_main_thread()
        bits, security = _key_bits(n)
        self.n = n
        self.layers = _network(n)
        self.swaps = sint.Array(max(sum(layer[4] for layer in self.layers), 1))
        keys = self._keys = self._new_keys(bits)
        counter = _counter(n)

        def sort_layer(p, r, d, offset, m):
            for j in _pieces(counter, m, MAX_COMPARISONS):
                low = keys.address + j + j / p(j) * p(j) + r(j)
                swap = _load(low + d(j)).less_than(_load(low), bits + 1, security)
                swap.store_in_mem(self.swaps.address + offset(j) + j)
                _end_block()
            self._swap_layer(keys, 1, counter, p, r, d, offset, m)

        self._each_layer(sort_layer)

    def _new_keys(self, bits):
        """ Secret random keys: the order depends on nothing else. Only a test may replace this. """
        keys = sint.Array(self.n)
        sint.get_random_int(bits, size=self.n).store_in_mem(keys.address)
        return keys

    def _each_layer(self, body, backwards=False):
        """ body(p, r, d, offset, m) for every layer. The layers are a loop at run time, where all layers with
        the same m share their code: unrolled, 1024 elements take many minutes to compile.
        p, r, d and offset are functions that give the value as often as their argument is long. """
        layers = self.layers[::-1] if backwards else self.layers
        if not layers:
            return
        table = regint.Matrix(len(layers), 5)
        for i, layer in enumerate(layers):
            for j, x in enumerate(layer):
                table[i][j] = x
        current = regint.Array(5)

        def spread(k):
            return lambda like: regint.load_mem(regint(current.address + k, size=len(like)), size=len(like))

        @for_range(len(layers))
        def f(i):
            for k in range(5):
                current[k] = table[i][k]
            for m in sorted(set(layer[4] for layer in layers)):
                if_then(current[4] == m)
                body(spread(0), spread(1), spread(2), spread(3), m)
                end_if()

    def _swap_layer(self, data, columns, counter, p, r, d, offset, m):
        """ All swaps of one layer on the rows of data: one multiplication per pair of elements """
        for e in _pieces(counter, m * columns, MAX_MULTIPLICATIONS):
            block = p(e) * columns
            low = data.address + e + e / block * block + r(e) * columns
            high = low + d(e) * columns
            a, b = _load(low), _load(high)
            change = _load(self.swaps.address + offset(e) + e / columns) * (b - a)
            (a + change).store_in_mem(low)
            (b - change).store_in_mem(high)
            _end_block()

    def _move(self, data, backwards):
        _only_main_thread()
        _check_rows(self.n, data)
        columns = _shape(data)[1]
        res = _new_like(data)
        counter = _counter(self.n * columns)
        sint.load_mem(data.address, size=self.n * columns).store_in_mem(res.address)
        _end_block()
        self._each_layer(lambda *layer: self._swap_layer(res, columns, counter, *layer), backwards)
        return res

    def apply(self, data):
        """ A new array, or a new matrix with its rows, in the secret order """
        return self._move(data, False)

    def undo(self, data):
        """ The inverse of apply """
        return self._move(data, True)

    def apply_both(self, M):
        """ Rows and columns of a square matrix in the same secret order """
        return self._both(M, self.apply)

    def undo_both(self, M):
        """ The inverse of apply_both """
        return self._both(M, self.undo)

    def _both(self, M, move):
        if _shape(M) != (self.n, self.n):
            raise CompilerError('Expected a square matrix with %d rows' % self.n)
        return _transpose(move(_transpose(move(M))))


def _open_and_count(shuffled):
    """ Opens positions that a fresh shuffle moved, and counts how many of 0..n-1 are among them. """
    n = shuffled.length
    opened = sint.load_mem(shuffled.address, size=n).reveal()
    # regint keeps only 64 bits of an opened value: look at all its bits
    position = regint(opened % 2 ** 30)
    valid = position < n
    for done in range(30, get_program().P.bit_length(), 30):
        opened = opened >> 30
        valid *= regint(opened % 2 ** 30) == 0
    positions, seen, valids = [regint.Array(n) for i in range(3)]
    (position * valid).store_in_mem(positions.address)
    valid.store_in_mem(valids.address)
    regint(0, size=n).store_in_mem(seen.address)
    found = MemValue(regint(0))
    _end_block()

    @for_range(n)
    def f(i):
        position = positions[i]
        before = seen[position]
        new = valids[i] * (1 - before)
        seen[position] = before + new
        found.write(found.read() + new)

    return positions, found.read()


def _open_positions(shuffled):
    """ Opens positions that a fresh shuffle moved. They must be exactly 0..n-1, or the run stops. """
    positions, found = _open_and_count(shuffled)
    if_then(found != shuffled.length)
    runtime_error('not a permutation')
    end_if()
    return positions


def _public_rows(positions, columns):
    """ Offsets of all elements, and of the same elements of the rows at the public positions """
    n = positions.length
    e = regint.load_mem(_counter(n * columns).address, size=n * columns)
    row = regint.load_mem(positions.address + e / columns, size=n * columns)
    return e, row * columns + e % columns


def _identity(n):
    res = sint.Array(n)
    sint(regint.load_mem(_counter(n).address, size=n), size=n).store_in_mem(res.address)
    _end_block()
    return res


def _check_permutation(permutation):
    if _shape(permutation)[1] != 1 or permutation.value_type is not sint or isinstance(permutation, Matrix):
        raise CompilerError('A permutation is an Array of sint')
    return permutation.length


def random_permutation(n):
    """ The numbers 0..n-1 in a secret uniform order """
    return Shuffle(n).apply(_identity(n))


def apply_permutation(permutation, data):
    """ result[permutation[i]] = data[i], for an Array or the rows of a Matrix """
    n = _check_permutation(permutation)
    _check_rows(n, data)
    shuffle = Shuffle(n)
    positions = _open_positions(shuffle.apply(permutation))
    shuffled = shuffle.apply(data)
    res = _new_like(data)
    e, target = _public_rows(positions, _shape(data)[1])
    _load(shuffled.address + e).store_in_mem(res.address + target)
    _end_block()
    return res


def apply_inverse(permutation, data):
    """ result[i] = data[permutation[i]], for an Array or the rows of a Matrix """
    n = _check_permutation(permutation)
    _check_rows(n, data)
    shuffle = Shuffle(n)
    positions = _open_positions(shuffle.apply(permutation))
    moved = _new_like(data)
    e, source = _public_rows(positions, _shape(data)[1])
    _load(data.address + source).store_in_mem(moved.address + e)
    _end_block()
    return shuffle.undo(moved)


def inverse(permutation):
    """ result[permutation[i]] = i """
    return apply_permutation(permutation, _identity(_check_permutation(permutation)))


def compose(first, second):
    """ The permutation that does `first` and then `second`: result[i] = second[first[i]] """
    _check_permutation(second)
    return apply_inverse(first, second)
