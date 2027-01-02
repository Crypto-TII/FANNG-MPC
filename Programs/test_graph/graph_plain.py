# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.

""" Dijkstra on public weights: what Compiler/mpc_graph_lib.py must return. Used by test_graph.mpc. """

T = 99999  # no edge


def dijkstra_plain(weights, source):
    """ Distances from source, and the vertex before each one on a shortest path (T if there is none).
    Vertices at the same distance are visited by their number. """
    n = len(weights)
    distance = [T] * n
    alpha = [T] * n
    distance[source] = 0
    left = set(range(n))
    while left:
        v = min(left, key=lambda i: (distance[i], i))
        left.remove(v)
        for j in left:
            if distance[v] + weights[v][j] < distance[j]:
                distance[j] = distance[v] + weights[v][j]
                alpha[j] = v
    return distance, alpha


if __name__ == '__main__':
    print(dijkstra_plain([[T, 7, 5, 1, T], [T, T, 2, 4, T], [T, T, T, T, 9], [T, T, 2, T, 2], [T, T, T, T, T]], 0))
