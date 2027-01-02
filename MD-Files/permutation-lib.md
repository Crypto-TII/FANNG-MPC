# Permutation library

[`Compiler/permutation_lib.py`](../Compiler/permutation_lib.py) permutes secret arrays and the rows of secret matrices, of type `sint` or `sfix`. Every function returns a new array or matrix and leaves its input as it was.

## Shuffle in an order that nobody knows

`order = Shuffle(n)` makes a new random order of `n` elements. No player knows it. The same object can move several arrays and matrices alike.

| function | result |
|--|--|
| `order.apply(data)` | an array, or the rows of a matrix, in the new order |
| `order.undo(data)` | the inverse of `apply` |
| `order.apply_both(M)` | rows and columns of a square matrix, both in the new order |
| `order.undo_both(M)` | the inverse of `apply_both` |
| `random_permutation(n)` | the numbers 0 to n-1 in a new random order, as a secret array |

## Example

```python
from Compiler.permutation_lib import Shuffle, apply_permutation, inverse

salaries = sfix.Array(4)
records = sint.Matrix(4, 2)
for i, (salary, age, team) in enumerate([(10.5, 31, 1), (-2.25, 45, 2), (7, 28, 1), (3.5, 52, 3)]):
    salaries[i] = sfix(salary)
    records[i][0], records[i][1] = sint(age), sint(team)

# one secret order for both, and back
order = Shuffle(4)
mixed_salaries = order.apply(salaries)
mixed_records = order.apply(records)
again = order.undo(mixed_salaries)
print_ln('first salary: %s', again[0].reveal())  # 10.5

# a secret permutation: element i goes to place permutation[i]
permutation = sint.Array(4)
for i, x in enumerate([2, 0, 3, 1]):
    permutation[i] = sint(x)
moved = apply_permutation(permutation, salaries)  # -2.25, 3.5, 10.5, 7
back = apply_permutation(inverse(permutation), moved)
```

More examples are in [`test_permutation_lib`](../Programs/test_permutation_lib/test_permutation_lib.mpc).

## Apply a secret permutation

Here the permutation is data: an array of `sint` that holds every number from 0 to n-1 once.

| function | result |
|--|--|
| `apply_permutation(p, data)` | `result[p[i]] = data[i]`: element i goes to place `p[i]` |
| `apply_inverse(p, data)` | `result[i] = data[p[i]]` |
| `inverse(p)` | the inverse permutation: `result[p[i]] = i` |
| `compose(first, second)` | does `first`, then `second`: `result[i] = second[first[i]]` |

If `p` is not a permutation, the run stops with `User exception: not a permutation`, before anything else is opened. At that point the players have seen which values `p` holds, but not where they were.

## Sort by a secret key, and rotate

| function | result |
|--|--|
| `sort_by_key(keys, data, bits)` | the elements or rows of `data`, from the smallest to the largest key. Elements with equal keys stay in the order they had |
| `rotate(data, offset)` | `result[(i + offset) % n] = data[i]`, for a secret offset (`sint`) from 0 to n-1 |

`keys` is an array of `sint` or `sfix`, one key per row. To get the sorted keys too, put them in a column of `data`. Keys are signed numbers of `bits` bits, from -2^(bits-1) to 2^(bits-1) - 1. Without `bits`, this is the length of the usual comparisons: 64 for `sint` with a 128-bit prime, 41 for `sfix`. Shorter keys cost less.

Neither function checks the range of the keys or of the offset. **If a player enters them, the program must check them first** ([why](revealing-values.md#what-no-check-finds-values-out-of-range)): values out of range give wrong results and can show something about themselves.

## Choose a method

`Shuffle(n, method, columns)` can make the order in four ways, or take one that an offline run made. The compiler prints the one it takes.

| method | how | needs |
|--|--|--|
| `'sort'` | a sorting network on secret random keys | a long prime, see [Limits](#limits) |
| `'waksman'` | enough players, so that one is honest, each give the secret control bits of a Waksman network | nothing: every test set works |
| `'reshare'` | each pair of three players moves the data in an order that the third does not know | Shamir sharing with three players and threshold one, and a prime of more than 80 bits (test set 1) |
| `'matrix'` | the same players as in `waksman` each give the matrix of a permutation, and the data is multiplied with one after the other | at most 512 rows: every test set works |
| `'stored'` | a shuffle of `waksman` that the players made and checked in an offline run | `-mode online`, see [below](#shuffles-made-in-the-offline-run) |
| `'auto'` (default) | the cheapest one that the sharing allows, never `stored`, and `matrix` only with dealers | |

`auto` takes `reshare` if it can. If not, it counts opened values and random bits: 370 for each swap of `sort` and 3 for each swap of `waksman`, and for both 2 more for each column that is moved. Say with `columns` how many you will move in all; the default is 1. `waksman` has one network for each player who gives bits: t + 1 players for Shamir sharing with threshold t, all players for full threshold, a smallest qualified set for other sharings. So `auto` takes `waksman`, unless you move many columns. With two such players `sort` gets cheaper from 329 columns for 16 elements and 4028 for 128, and never for 1024. If the prime is too short for `sort`, `auto` takes `waksman`.

`matrix` moves data in few rounds: one for each player who gives a matrix, where `waksman` needs 2t - 1, with t = log2(n) rounded up. It needs much more material: n² products for each of these players and each column. So `auto` never takes it with ordinary triples. Name it yourself for few elements on a slow network.

The functions for secret permutations below also have the argument `method`.

### Matrix triples of dealers

`Shuffle(n, 'matrix', dealers=True)` takes the products from [matrix triples](matrix-triple-loading.md) in the table `share`, which the program loads when it moves data. Then a move opens the matrices and the data once and needs no ordinary triples.

- It is for two players with full threshold and one MAC key, as all matrix triples of the [converter](converter.md). On other sharings it is a compiler error.
- **The players trust the dealers.** Nobody checks these triples. Dealers who work together with a player can learn the order, and a wrong triple gives wrong data. So `auto` takes them only if you write `Shuffle(n, 'auto', columns, dealers=True)`, and only if that is cheaper by the count below.
- There are two types, in `TRIPLE_TYPES.SHUFFLE`: 777770 for parts of 16 x 16 times 16 x 16 values, and 777771 for 128 x 128 times 128 x 16. The data is cut into such parts and filled up with zeros. The compiler takes the type that opens less. Best are 16 or 128 rows and a multiple of 16 columns, all in one `apply`.
- One `apply` or `undo` takes r²·m triples for each of the two players, where r is the number of parts of 16 (or 128) rows and m the number of parts of 16 columns. Every triple is used once: it is deleted from the table before it is used.
- Dealers must make triples of these types. `Scripts/mock-converter.py` does it for tests (`docker/run-case.sh C2`). We have not tried them with the real converter.

`auto` counts 3 opened values and input masks for each entry of a matrix, and the opened values of the move: for 16 rows and 16 columns 512 for each player. By this count, matrix triples are cheaper than `waksman` from 12 columns for 16 elements and from 163 for 128, and never for 100 or 256, because parts are not full or too many.

### Shuffles made in the offline run

With [separate offline and online runs](offline-online.md), which are experimental, the players can make the orders beforehand. The option `-shuffles` of the offline run says how many, as elements:how many. Here ten for 128 elements and one for 1024:

```bash
./Player.x -mode offline -max 20000,100,1000 -shuffles 128:10,1024:1 0 Programs/my_program
./Player.x -mode online -batch <id printed by the offline run> 0 Programs/my_program
```

`Shuffle(128, 'stored')` takes the next one from the batch. Making the order then needs no communication and no other material. Moving data costs the same as with `waksman`, so the batch also needs triples. `auto` never takes a stored shuffle.

- **Each is used once.** Like all material of a batch, a block of shuffles is erased in the storage before it is used. One `Shuffle` object can still move several arrays alike. Every time the program runs the line `Shuffle(n, 'stored')`, for example in a loop, it takes another one.
- Ask for one for each time that the program makes a shuffle with this n. A run that has too few stops, and the batch is lost. At its end, an online run prints the options for the same program.
- In the normal mode the run stops with `stored shuffles come from a batch`.

`waksman` and `matrix` also work with `-mode online`. They then take input masks (`-maxI`) and squares from the batch.

### Values that you open

If you open values that were shuffled, use each `Shuffle` for one such opening only. Two arrays opened after the same shuffle show which of their elements belong together.

## Limits

- The method `sort` needs a prime that is long enough to compare the keys: 97 bits for 16 elements, 108 for 128 and 118 for 1024. A shorter prime is a compiler error, so the test sets with a 32-bit prime can only use `waksman` and `matrix`. The 128-bit primes of the other test sets allow up to 8192 elements.
- The place of the data must be known when compiling. To permute a row that is picked at run time, copy it to an `Array` first.
- `sort_by_key` needs a prime of 107 + t + s bits for 64-bit keys, where t is log2(n) rounded up and s the bit length of the number of swaps. With a 128-bit prime this allows 256 keys of 64 bits; give `bits` for more.
- `rotate` needs a prime of 42 + t bits. A shorter one is a compiler error.
- Compile the program again for every `Data/SharingData.txt`. A run with another prime than the compiler saw stops with `User exception: the program was compiled for another prime`, because the checks depend on it.
- `reshare` moves at most 131072 rows. `auto` takes another method for more.
- `waksman`, `stored` and `matrix` need players 0 to 30 to be enough.
- `stored` works with 2 to 65536 elements. In MySQL a shuffle must fit in one packet (`max_allowed_packet`); otherwise the offline run refuses to start.
- `matrix` works with at most 512 rows; more is a compiler error. Each player gives its n² values as one private input, and a run keeps at most 1,000,000 input masks (`max_IO_sacrifice` in `src/config.h`). With 1024 rows it would wait for ever. Compiling took 11 minutes for 1024 rows and 3 minutes for 512.
- Only in the main thread; in other threads it is a compiler error.
- Compiling takes about a minute for a shuffle of 1024 elements.

## Costs, and other systems
How each method works, why it is safe, its rounds, material and measured times are in [how the permutation library works](permutation-lib-design.md). MP-SPDZ, another MPC system, shuffles [2 to 12 times faster](permutation-lib-design.md#measured-against-mp-spdz).
