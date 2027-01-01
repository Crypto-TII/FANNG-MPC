# mpc_graph_theory_lib (an `SCALE-MAMBA` implementation for Basic Graph Theory)

[![forthebadge](https://forthebadge.com/images/badges/as-seen-on-tv.svg)](https://github.com/Crypto-TII/mpc_graph_theory_lib)\
This repository includes (currently we only recommend experimentation):

* Basic random sampling using `Dijkstra` with cubic complexity from Aly et al.
* Improved `Dijkstra` with quadratic complexity from Aly and Cleemput.

## Use

```python
from Compiler.mpc_graph_lib import dijkstra_optimized, T

# weights[i][j] is the weight from vertex i to vertex j; T means no edge
weights = [[sint(x) for x in row] for row in [[T, 7, 5, 1], [T, T, 2, 4], [T, T, T, 9], [T, 3, 2, T]]]
before = dijkstra_optimized(weights, 0)
print_ln('the vertex before 2 is %s', before[2].reveal())  # 3
```

`dijkstra_optimized(weights, source)` is in [`mpc_graph_lib.py`](../Compiler/mpc_graph_lib.py).

- `weights` is a square list of lists or a `Matrix` of `sint`. The weights are integers from 0 to `T` = 99999. They need not be symmetric. The input stays as it was.
- `source` is a public number, known when compiling.
- The result is a list of `sint`, in the order of the vertices. Entry j is the vertex before j on a shortest path from `source`. It is `T` for `source` itself and for a vertex that cannot be reached. A path of length `T` or more counts as no path.
- Of several shortest paths, the result always names the same one: vertices at the same distance are visited in the order of their numbers.

## What the players see

The number of vertices and the source are public. The program also opens, in every step, which position is visited next. This must not show which vertex it is, because the order of the vertices depends on the secret weights.

So the weight table (rows and columns alike), the first distances and the numbers of the vertices are first put in one secret random order, with a new [`Shuffle`](permutation-lib.md) for every call. Nobody knows this order.

- Which vertex comes next depends only on the distances and the numbers of the vertices, never on their positions. This also holds for vertices at the same distance and for those that cannot be reached.
- No position is opened twice. So each opened position is uniform among those that are left, for all weights from 0 to `T`. Other weights break this: see [Limits](#limits).
- The result goes back to the original order without opening anything.

If the positions decided between equal distances, the opened values would show that two distances are equal.

The order is uniform up to the statistical error of one `Shuffle`, below 2^-39 ([details](permutation-lib.md#how-it-works)).

**Versions before the security release** opened the positions without the secret order. The players could see the order in which the vertices were visited. The results were also wrong for most graphs, because columns and results were not moved along with the rows.

## Limits

- The limits of the [permutation library](permutation-lib.md#limits) hold, so it runs only in the main thread. The comparisons need a prime of 107 bits or more, and the shuffle of a large graph can need a longer one: the compiler says so.
- **The program must make sure that every weight is from 0 to `T`.** `dijkstra_optimized` does not check it. A player that enters one very large weight can read from the opened positions whether a weight of another player is above a number of its choice. The MAC check does not see this, because nothing is forged. A comparison such as `weight < T` has the same problem and is no check. Let the players enter each weight as 17 bits and check the bits. 17 bits reach 131071, so then also check that `weight > T` opens to 0 ([how](revealing-values.md#what-no-check-finds-values-out-of-range)).

## Cost

Measured with three parties on one busy machine, 2.5 CPUs in all (test set 4, `open_check_gap 0`, no test switches, a first stock of material made before the timer starts). "Before" is the version without the secret order, which was not secure.

| n | version | rounds | triples | bits | time |
|--|--|--|--|--|--|
| 8 | before | 304 | 7,069 | 6,090 | 1.1 to 1.4 s |
| 8 | now | 276 | 8,792 | 7,996 | 1.4 to 1.5 s |
| 16 | before | 1,112 | 29,509 | 25,410 | 4.1 to 4.2 s |
| 16 | now | 656 | 37,028 | 31,953 | 3.7 to 4.0 s |

The secret order costs about a quarter more triples. There are fewer rounds because the next vertex is now found by comparing in pairs, as in a tournament, and because the updates of one step share their rounds.

## Tests

[`test_graph.mpc`](../Programs/test_graph/test_graph.mpc) compares the library with plain Python on random graphs: symmetric, asymmetric, with vertices that cannot be reached and with equal distances. It also checks with a chi-square test that the opened positions are uniform. Run it with `Scripts/test.sh test_graph -O3 -l`.

## License
## Contact Information:
If you have questions please contact any of the authors. Current repo maintainer is: [Abdelrahaman ALY](mailto:abdelrahaman.aly@tii.ae). 
### Authors: 
Abdelrahaman ALY
