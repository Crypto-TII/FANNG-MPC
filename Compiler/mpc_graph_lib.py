# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.

from Compiler.types import regint, sint
from Compiler.library import print_ln, print_str
from Compiler.permutation_lib import Shuffle, _end_block
T = 99999


def test_print_vector_secret(V):
    [print_str("%s ", v.reveal()) for v in V]
    print_ln(" ")


def ternary_operator(c, if_true, if_false):
    return c * (if_true - if_false) + if_false


def _secret_array(values):
    res = sint.Array(len(values))
    for i, x in enumerate(values):
        res[i] = sint(x)
    return res


def _secret_matrix(rows):
    n = len(rows)
    res = sint.Matrix(n, n)
    for i in range(n):
        for j in range(n):
            res[i][j] = sint(rows[i][j])
    return res


def _smallest(items):
    """ The pair with the smallest key, from a list of pairs (key, value) with different keys """
    while len(items) > 1:
        pairs = zip(items[::2], items[1::2])
        left = items[2 * len(pairs):]
        items = []
        for a, b in pairs:
            c = b[0] < a[0]
            items.append([ternary_operator(c, y, x) for x, y in zip(a, b)])
        items += left
    return items[0]


def dijkstra_optimized(weights, source):
    """ For every vertex the one before it on a shortest path from source, or T if there is none (and for source).

    weights[i][j] is the secret weight from i to j, from 0 to T, where T means no edge; source is public.
    The caller must check this range for weights that a player enters: other weights can show weights of other players.
    Each step opens which position is visited next. All positions are in one fresh secret order (Aly et al.), and
    vertices at the same distance are visited by their number, never by their position. So the opened positions are
    uniform, whatever the weights are. """
    n = len(weights)
    # the method sort opens nothing but masked values: test_graph counts all others
    order = Shuffle(n, 'sort')
    p_weights = order.apply_both(_secret_matrix(weights))
    distance = order.apply(_secret_array([0 if i == source else T for i in range(n)]))
    vertex_id = order.apply(_secret_array(range(n)))
    alpha = _secret_array([T] * n)
    # the positions, all public: the visited ones first. Only this list is swapped, the secret data stays in place
    positions = regint.Array(n)
    for i in range(n):
        positions[i] = i

    # the last vertex has no other one to update
    for i in range(n - 1):
        _end_block()
        left = [positions[j] for j in range(i, n)]
        v = _smallest([(distance[p] * n + vertex_id[p], i + j) for j, p in enumerate(left)])[1]
        v_open = regint(v.reveal())
        current, other = positions[v_open], left[0]
        _end_block()
        positions[v_open] = other
        _end_block()
        positions[i] = current
        _end_block()

        d, name, row = distance[current], vertex_id[current], p_weights[current]
        updates = []
        for p in [positions[j] for j in range(i + 1, n)]:
            a = d + row[p]
            c = a < distance[p]
            updates.append((p, ternary_operator(c, a, distance[p]), ternary_operator(c, name, alpha[p])))
        # all writes after all reads, so that the assembler puts the comparisons in the same rounds
        for p, new_distance, new_alpha in updates:
            distance[p] = new_distance
            alpha[p] = new_alpha
    _end_block()
    return list(order.undo(alpha))
