# Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.

"""
Permutations of secret arrays and matrices (sint and sfix), see MD-Files/permutation-lib.md.

Shuffle: with the methods sort and waksman, the secret swap bits of a network move the data.
- sort: every element gets a secret random key, and a sorting network (Batcher, Knuth's Algorithm M) sorts the keys.
- waksman: some players, one of them honest, each draw a permutation and give the bits of its Waksman network
  (Keller and Scholl 2014, section 4.3).
- reshare: each pair of three players moves the shares in an order that the third does not know, and shares them again
  (Laur, Willemson and Zhang 2011). A tag on every value shows if a player changed one (see _ReshareShuffle).
Sort by a key: the same sorting network on the keys of the program.
Secret permutation: shuffle the positions, open them, move in the clear (Hamada et al. 2014, Asharov et al. 2022).
"""

import itertools

from Compiler.exceptions import CompilerError
from Compiler.instructions import private_perm, sumc, sums, vreshare_perm
from Compiler.instructions_base import reset_global_vector_size, set_global_vector_size
from Compiler.library import for_range, get_program, get_tape, if_then, end_if, runtime_error
from Compiler.types import Array, Matrix, MemValue, cint, regint, sfix, sint

# Equal keys in a shuffle, and all its comparisons together: each goes wrong with probability below 2^-SECURITY
SECURITY = 40
# Largest vectors of one step. An opening has at most 600000 values (MD-Files/open-huge-vectors-workaround.md):
# a multiplication opens 2 per element, the widest round of a comparison about 130.
MAX_MULTIPLICATIONS = 2 ** 17
MAX_COMPARISONS = 2 ** 11
# Bits of the random numbers of the method reshare. The sum of n values and tags is 0 by chance with probability below
# n * 2^-CHECK_BITS
CHECK_BITS = 2 * SECURITY
# Most rows of the method reshare. A column and its tags are one multiplication, and the error bound is for so many
MAX_RESHARE = 2 ** 17
# Opened values and random bits for one swap bit, measured (MD-Files/permutation-lib.md). Moving data opens 2 per column
SORT_COST = 370
WAKSMAN_COST = 3


def _only_main_thread():
    """ The memory used here has fixed addresses: two threads in the same code would mix their values. """
    if get_program().curr_tape is not get_program().tapes[0]:
        raise CompilerError('permutation_lib works only in the main thread')


def _comparison_security(n, bits):
    """ Statistical security of each comparison when a network sorts n keys of this many bits, so that all of them
    together have SECURITY bits. A compiler error if the prime is too short. """
    swaps = sum(layer[4] for layer in _network(n))
    security = max(SECURITY, get_program().security) + swaps.bit_length()
    # the comparison opens a (bits + 1)-bit difference under a mask that is `security` bits longer
    needed = bits + 1 + security + 2
    if get_program().P.bit_length() < needed:
        raise CompilerError('Sorting %d keys of %d bits needs a prime of %d bits or more' % (n, bits, needed))
    return security


def _key_bits(n):
    """ Bits of the random keys of n elements, so that two are equal with probability below 2^-SECURITY, and the
    security of each comparison """
    bits = SECURITY + 2 * (n - 1).bit_length()
    return bits, _comparison_security(n, bits)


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


def _waksman_network(n):
    """ The same for Waksman's network, the switches on the inputs first, then those on the outputs. The runtime
    computes the control bits for this order (src/Processor/Waksman.cpp, which explains the network). """
    inputs, outputs = [], []
    d = 1
    while d < n:
        m = len([i for i in range(n - d) if i & d == 0])
        inputs.append((d, 0, d, m))
        # a part with an even number of elements does not need its last switch
        outputs.insert(0, (d, 0, d, m - len([i for i in range(d) if len(range(i, n, d)) % 2 == 0])))
        d *= 2
    layers, offset = [], 0
    for p, r, d, m in inputs + outputs:
        if m > 0:
            layers.append((p, r, d, offset, m))
            offset += m
    return layers


def _is_qualified(rows, target, P):
    """ Whether the target is a combination of the rows mod P """
    target = [x % P for x in target]
    rows = [[x % P for x in row] for row in rows]
    while rows:
        row = rows.pop()
        pivots = [i for i, x in enumerate(row) if x]
        if pivots:
            i = pivots[0]
            inverse = pow(row[i], P - 2, P)
            for other in rows + [target]:
                factor = other[i] * inverse
                other[:] = [(x - factor * y) % P for x, y in zip(other, row)]
    return not any(target)


def _enough_players(sharing):
    """ A smallest set of players with at least one honest one, which is a set that can reconstruct. `sharing` is
    the content of Data/SharingData.txt: the prime, three numbers that start with the type, the generator matrix
    with its size, and how many of its rows each player has. The secret is the sum of the columns. """
    numbers = [int(x) for x in sharing.split()]
    P, sharing_type, rows, columns = numbers[0], numbers[1], numbers[4], numbers[5]
    if sharing_type in (0, 1):  # all players for full threshold, t + 1 for Shamir
        return range(columns)
    matrix = [numbers[6 + i * columns:6 + (i + 1) * columns] for i in range(rows)]
    counts = numbers[7 + rows * columns:][:numbers[6 + rows * columns]]
    ends = [sum(counts[:i + 1]) for i in range(len(counts))]
    for size in range(1, len(counts) + 1):
        for players in itertools.combinations(range(len(counts)), size):
            if _is_qualified([row for i in players for row in matrix[ends[i] - counts[i]:ends[i]]], [1] * columns, P):
                return list(players)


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


def _parts(opened):
    """ An opened vector in parts of 30 bits, as a regint keeps only 64 bits of it """
    for done in range(0, get_program().P.bit_length(), 30):
        yield regint(opened % 2 ** 30)
        opened = opened >> 30


def _stop_if_other_prime():
    """ The checks here look at as many bits as the prime has when compiling, and the error bounds are for its length.
    So the run must use the same prime. """
    prime, rest = cint(0), get_program().P
    limbs = []
    while rest:
        limbs.append(rest % 2 ** 30)
        rest >>= 30
    for limb in reversed(limbs):
        prime = prime * 2 ** 30 + int(limb)
    _stop_unless_zero(prime, 'the program was compiled for another prime')


class _Network(object):
    """ A secret uniform order of n elements that no player knows: the layers of a network and its secret swap bits.
    It can move several arrays and matrices alike, and move them back. """

    def __init__(self, n, layers):
        _only_main_thread()
        _stop_if_other_prime()
        self.n = n
        self.layers = layers
        self.swaps = sint.Array(max(sum(layer[4] for layer in layers), 1))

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
        sint.load_mem(data.address, size=self.n * columns).store_in_mem(res.address)
        _end_block()
        self._move_in_place(res, columns, backwards)
        return res

    def _move_in_place(self, data, columns, backwards):
        counter = _counter(self.n * columns)
        self._each_layer(lambda *layer: self._swap_layer(data, columns, counter, *layer), backwards)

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


class _Sort(_Network):
    """ The order that sorts the Array keys, from the smallest. They must differ by less than 2^bits. The keys are
    sorted in place. """

    def __init__(self, keys, bits):
        security = _comparison_security(keys.length, bits)
        _Network.__init__(self, keys.length, _network(keys.length))
        counter = _counter(self.n)

        def sort_layer(p, r, d, offset, m):
            for j in _pieces(counter, m, MAX_COMPARISONS):
                low = keys.address + j + j / p(j) * p(j) + r(j)
                swap = _load(low + d(j)).less_than(_load(low), bits + 1, security)
                swap.store_in_mem(self.swaps.address + offset(j) + j)
                _end_block()
            self._swap_layer(keys, 1, counter, p, r, d, offset, m)

        self._each_layer(sort_layer)


class _SortShuffle(_Sort):
    """ Secret random keys: the order depends on nothing else """

    def __init__(self, n):
        bits = _key_bits(n)[0]
        self._keys = sint.Array(n)
        sint.get_random_int(bits, size=n).store_in_mem(self._keys.address)
        _Sort.__init__(self, self._keys, bits)


class _WaksmanShuffle(_Network):
    def __init__(self, n):
        players = _enough_players(open('Data/SharingData.txt').read())
        if max(players) > 30:
            raise CompilerError('The Waksman shuffle works with players 0 to 30 only')
        network = _waksman_network(n)
        size = sum(layer[4] for layer in network)
        _Network.__init__(self, n, [(p, r, d, offset + k * size, m)
                                    for k in range(len(players)) for p, r, d, offset, m in network])
        if size == 0:
            return
        for k, player in enumerate(players):
            bits = sint(size=size)
            set_global_vector_size(size)
            private_perm(bits, player, n, sum(2 ** i for i in players))
            reset_global_vector_size()
            bits.store_in_mem(self.swaps.address + k * size)
            _end_block()
        self._check_bits()

    def _check_bits(self):
        """ Stops the run if a swap bit is not 0 or 1. Nothing that depends on the bits is opened before. """
        size = self.swaps.length
        for e in _pieces(_counter(size), size, MAX_MULTIPLICATIONS):
            bits = _load(self.swaps.address + e)
            _stop_unless_zero((bits.square() - bits).reveal(), 'a control bit is not 0 or 1')


def _stop_unless_zero(opened, message):
    wrong = cint(0)
    for part in _parts(opened):
        count = cint()
        sumc(count, cint(part != 0, size=len(opened)), len(opened))
        wrong += count
    if_then(regint(wrong) != 0)
    runtime_error(message)
    end_if()


def _can_reshare():
    """ Shamir sharing, three players, threshold one (each player has one share), and a prime that is long enough """
    numbers = [int(x) for x in open('Data/SharingData.txt').read().split()]
    return numbers[1] == 1 and numbers[4:6] == [3, 2] and get_program().P.bit_length() > CHECK_BITS


def _powers(x, counter):
    """ Memory with x^0, ..., x^(n-1) for a public x. The counter has 0..n-1. """
    n = counter.length
    res = cint.Array(2 ** (n - 1).bit_length())
    res[0] = 1
    factor = cint.Array(1)
    factor[0] = x
    _end_block()
    for i in range((n - 1).bit_length()):
        e = regint.load_mem(counter.address, size=2 ** i)
        known = cint.load_mem(res.address + e, size=len(e))
        (known * _spread(cint, factor, len(e))).store_in_mem(res.address + 2 ** i + e)
        factor[0] = factor[0] * factor[0]
        _end_block()
    return res


def _spread(t, array, size):
    """ The first value of an array, as a vector """
    return t.load_mem(regint(array.address, size=size), size=size)


class _ReshareShuffle(_Network):
    """ Three steps: in each, two players move the shares in an order that the third does not know. So every player
    misses one of the three orders.

    A player who cheats in a step can only add values of its choice to the result (Processor_IO.h). So every value x
    goes with a tag key * x, for a secret random key, and after every step a random combination of tag - key * x must
    be 0. Errors pass only if the player guesses the key or the combination, whatever the data is. A check at the end
    is not enough: a player could add a value in its first step and take it away in its second one. The run would go
    on only if the player guesses where the order of the other two has put it. """

    def __init__(self, n):
        if not _can_reshare():
            raise CompilerError('The reshare shuffle needs Shamir sharing with 3 players, threshold 1 and a prime of '
                                'more than %d bits' % CHECK_BITS)
        if n > MAX_RESHARE:
            raise CompilerError('The reshare shuffle works with at most %d rows' % MAX_RESHARE)
        _Network.__init__(self, n, [])
        # the players derive their orders from this number: another one for every shuffle
        self.number = cint.Array(1)
        self.number[0] = sint.get_random_int(CHECK_BITS).reveal()
        _end_block()

    def _move_in_place(self, data, columns, backwards):
        step = min(columns, max(1, MAX_MULTIPLICATIONS / (2 * self.n)))
        for first in range(0, columns, step):
            self._move_columns(data, columns, first, min(step, columns - first), backwards)

    def _move_columns(self, data, columns, first, c, backwards):
        """ Moves c columns. The memory `work` has rows of c values and their c tags. """
        size = self.n * c
        counter = _counter(size)
        e = regint.load_mem(counter.address, size=size)
        work, key = sint.Array(2 * size), sint.Array(1)
        key[0] = sint.get_random_int(CHECK_BITS)
        _end_block()
        values = _load(data.address + e / c * columns + first + e % c)
        values.store_in_mem(work.address + e + e / c * c)
        (values * _spread(sint, key, size)).store_in_mem(work.address + e + e / c * c + c)
        _end_block()
        for left_out in (2, 1, 0) if backwards else (0, 1, 2):
            moved = sint(size=2 * size)
            vreshare_perm(2 * size, moved, sint.load_mem(work.address, size=2 * size),
                          _spread(cint, self.number, 2 * size), left_out, self.n, int(backwards))
            moved.store_in_mem(work.address)
            _end_block()
            self._check_tags(work, key, counter, c)
        _load(work.address + e + e / c * c).store_in_mem(data.address + e / c * columns + first + e % c)
        _end_block()

    def _check_tags(self, work, key, counter, c):
        size = counter.length
        e = regint.load_mem(counter.address, size=size)
        # opened only now: nobody could know it when the values were shared
        weights = _powers(sint.get_random_int(CHECK_BITS).reveal(), counter)
        sum_of_values, sum_of_tags = sint(), sint()
        weight = cint.load_mem(weights.address, size=size)
        sums(sum_of_values, _load(work.address + e + e / c * c) * weight, size)
        sums(sum_of_tags, _load(work.address + e + e / c * c + c) * weight, size)
        _stop_unless_zero((sum_of_tags - key[0] * sum_of_values).reveal(), 'a player changed the shuffled data')
        _end_block()


METHODS = {'sort': _SortShuffle, 'waksman': _WaksmanShuffle, 'reshare': _ReshareShuffle}


def _pick_method(n, columns):
    """ reshare if the sharing allows it, as it moves every value only three times. If not, the cheaper one of the
    others, in units of one opened value or random bit """
    if _can_reshare() and n <= MAX_RESHARE:
        return 'reshare'
    try:
        _key_bits(n)
    except CompilerError:
        return 'waksman'
    sort = sum(layer[4] for layer in _network(n))
    waksman = sum(layer[4] for layer in _waksman_network(n)) * len(_enough_players(open('Data/SharingData.txt').read()))
    return 'sort' if sort * (SORT_COST + 2 * columns) < waksman * (WAKSMAN_COST + 2 * columns) else 'waksman'


def Shuffle(n, method='auto', columns=1):
    """ A new secret uniform order of n elements that no player knows, an object with apply, undo, apply_both and
    undo_both. method is 'sort', 'waksman', 'reshare' or 'auto', which picks the cheapest one that the sharing allows, to
    make the order and to move `columns` columns in all. """
    if method == 'auto':
        method = _pick_method(n, columns)
    if method not in METHODS:
        raise CompilerError("No shuffle method '%s': use auto, %s" % (method, ', '.join(sorted(METHODS))))
    print 'Shuffle of %d elements: method %s' % (n, method)
    return METHODS[method](n)


def _open_and_count(shuffled):
    """ Opens positions that a fresh shuffle moved, and counts how many of 0..n-1 are among them. """
    n = shuffled.length
    opened = sint.load_mem(shuffled.address, size=n).reveal()
    parts = list(_parts(opened))
    position = parts[0]
    valid = position < n
    for part in parts[1:]:
        valid *= part == 0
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


def random_permutation(n, method='auto'):
    """ The numbers 0..n-1 in a secret uniform order """
    return Shuffle(n, method).apply(_identity(n))


def apply_permutation(permutation, data, method='auto'):
    """ result[permutation[i]] = data[i], for an Array or the rows of a Matrix """
    n = _check_permutation(permutation)
    _check_rows(n, data)
    shuffle = Shuffle(n, method, 1 + _shape(data)[1])
    positions = _open_positions(shuffle.apply(permutation))
    shuffled = shuffle.apply(data)
    res = _new_like(data)
    e, target = _public_rows(positions, _shape(data)[1])
    _load(shuffled.address + e).store_in_mem(res.address + target)
    _end_block()
    return res


def apply_inverse(permutation, data, method='auto'):
    """ result[i] = data[permutation[i]], for an Array or the rows of a Matrix """
    n = _check_permutation(permutation)
    _check_rows(n, data)
    shuffle = Shuffle(n, method, 1 + _shape(data)[1])
    positions = _open_positions(shuffle.apply(permutation))
    moved = _new_like(data)
    e, source = _public_rows(positions, _shape(data)[1])
    _load(data.address + source).store_in_mem(moved.address + e)
    _end_block()
    return shuffle.undo(moved)


def inverse(permutation, method='auto'):
    """ result[permutation[i]] = i """
    return apply_permutation(permutation, _identity(_check_permutation(permutation)), method)


def compose(first, second, method='auto'):
    """ The permutation that does `first` and then `second`: result[i] = second[first[i]] """
    _check_permutation(second)
    return apply_inverse(first, second, method)


def sort_by_key(keys, data, bits=None):
    """ The elements or rows of data, from the smallest to the largest secret key. Elements with equal keys stay in the
    order they had. Nothing is opened. Keys are from -2^(bits - 1) to 2^(bits - 1) - 1; without `bits`, their length is
    the one of the comparisons of their type. """
    _only_main_thread()
    n = _shape(keys)[0]
    if isinstance(keys, Matrix):
        raise CompilerError('The keys are an Array')
    _check_rows(n, data)
    bits = bits or (sfix.k if keys.value_type is sfix else get_program().bit_length)
    # the place makes the keys different, and equal ones keep their order
    places = regint.load_mem(_counter(n).address, size=n)
    different = sint.Array(n)
    (sint.load_mem(keys.address, size=n) * n + places).store_in_mem(different.address)
    _end_block()
    return _Sort(different, bits + (n - 1).bit_length()).apply(data)


def rotate(data, offset):
    """ result[(i + offset) % n] = data[i], for an Array or the rows of a Matrix. The secret offset is from 0 to
    n - 1. """
    _only_main_thread()
    n, columns = _shape(data)
    size = n * columns
    counter = _counter(size)
    length = (n - 1).bit_length()
    bits = sint.Array(max(length, 1))
    security = max(SECURITY, get_program().security)
    # the offset is opened under a mask that is `security` bits longer
    if get_program().P.bit_length() < length + security + 2:
        raise CompilerError('Rotating %d elements needs a prime of %d bits or more' % (n, length + security + 2))
    for j, bit in enumerate(sint(offset).bit_decompose(length, security)):
        bits[j] = bit
    res = _new_like(data)
    sint.load_mem(data.address, size=size).store_in_mem(res.address)
    _end_block()
    for j in range((n - 1).bit_length()):
        old, res = res, _new_like(data)
        for e in _pieces(counter, size, MAX_MULTIPLICATIONS):
            stay, move = _load(old.address + e), _load(old.address + (e + size - 2 ** j * columns) % size)
            bit = sint.load_mem(regint(bits.address + j, size=len(e)), size=len(e))
            (stay + bit * (move - stay)).store_in_mem(res.address + e)
        _end_block()
    return res
