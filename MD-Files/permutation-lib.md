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

### Which method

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

- It is for two players with full threshold and one MAC key, as all matrix triples of the [converter](test-cases-and-converter.md). On other sharings it is a compiler error.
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

## How it works

**Shuffle, method `sort`.** Every element gets a secret random key. A sorting network (Batcher's, as Algorithm M in Knuth, The Art of Computer Programming, volume 3) sorts the keys. The secret result of each comparison says whether two elements change places. These swap bits are stored and move the data, in reverse order for `undo`. Nothing is opened except masked values inside comparisons and multiplications.

**Shuffle, method `waksman`** ([Keller and Scholl 2014](https://eprint.iacr.org/2014/137), section 4.3). Each of the chosen players draws a uniform permutation and computes which switches of a Waksman network must cross (Waksman 1968; any number of elements as in Beauquier and Darrot 2002). It gives these bits as private input (instruction `PRIVATE_PERM`). The data goes through one network after the other.

**Shuffle, method `stored`.** In the offline run the same players as in `waksman` draw permutations and give the control bits as private input, and b² - b is opened for each bit b. The shares of the bits are stored only when all of these are 0 and the opened values passed their check.

**Shuffle, method `matrix`.** Each of the chosen players draws a uniform permutation and gives its matrix M as private input (also `PRIVATE_PERM`): entry (i, j) is 1 if element j goes to place i. The new data is M·X, and the next player's matrix is multiplied with that. To go back, the transposed matrices are used in the opposite order. With a matrix triple (A, B, A·B), the players open M - A and X - B and compute M·X = A·B + A·(X - B) + (M - A)·X on their own.

**Shuffle, method `reshare`** ([Laur, Willemson and Zhang 2011](https://eprint.iacr.org/2011/429)). Two players hold enough shares to know the secrets together: each secret is the sum of one part of each. Both move their parts in an order that comes from a key only these two know, and share them again between all three (instruction `RESHARE_PERM`). This is done for each of the three pairs. Every player misses one of the three orders, so nobody knows the whole one.

**Sort by a key.** The same sorting network as in `sort`, on the keys of the program. To keep equal keys in order, key k at place i becomes k·n + i, so that no two are equal. The network does the same steps for all keys, and nothing is opened except masked values.

**Rotation.** The offset is split into secret bits. Bit j decides if the data moves by 2^j places: one multiplication per value and bit.

**Secret permutation.** The positions are shuffled with a new `Shuffle`, then opened. What the players see is a uniformly random order. The data is moved in the clear, before or after the same shuffle (Hamada et al. 2014, Asharov et al. 2022). Every call makes its own shuffle.

**Security.** A player who cheats learns nothing and is caught when opened values are checked before the program uses them. This is the case with `open_check_gap 0` in `src/config.h`, the default. If you raise the gap, this statement does not hold.

With `waksman`, one of the players who give bits is honest, and its permutation is uniform and secret. So the whole order is uniform and secret, whatever the others choose. A cheater can give a value that is not 0 or 1. Every value b is checked before it is used: b² - b is opened, and the run stops with `User exception: a control bit is not 0 or 1` if it is not 0. For bits this is always 0 and says nothing. Any bits make a permutation, so nothing else has to be checked. There is no statistical error beyond the one of the check of opened values. The orders come from a 128-bit seed.

With `stored`, the same holds. The bits are not checked again online: a wrong one stops the offline run with `a control bit of a shuffle is not 0 or 1`, before the shuffle is stored. A stored block that was changed stops the online run. So does a wrong share, when a value that depends on it is opened and checked. Who reads the storages and key files of enough players learns the orders ([details](offline-online-design.md#6-what-remains-possible)).

With `matrix`, the order is uniform and secret for the same reason as with `waksman`. A cheater can give a matrix that loses or repeats rows. Before the matrices are used, three things are opened: b² - b for every entry b, and the sums of every row and of every column minus 1. All are 0 for the matrix of a permutation, so they say nothing about it. If they are 0, every entry is 0 or 1 and every row and column has exactly one 1, as n is smaller than the prime. There is no statistical error beyond the one of the check of opened values. Otherwise the run stops with `User exception: a player gave a matrix that is not the one of a permutation`.

With `reshare`, new shares are random, so a player sees nothing of the data or of the order it misses. A cheater can share something else than it should. The shares of the two honest players still fit together, and the result is the right one plus values that the cheater chose without knowing the data. This is what the check must find:

- Before the first step, every value x gets a tag k·x, where k is a new secret random number of 80 bits.
- After every step the players open a new random number r, and then the sum of (tag - k·x)·r^i over all values. It is 0 if nobody cheated, so it says nothing about the data.
- A cheater passes only if it guesses k or if r hits a root: below (N + 1)·2^-80 for N values, so below 2^-60 for the three checks of a step with up to 2^17 values. Whether a wrong value is found does not depend on the data. The run stops with `User exception: a player changed the shuffled data`.

Comparing the values before and after, as sets, would not do. A cheater could exchange two values that it guesses, and the run would go on only if the guess is right. One check at the end would not do either. A cheater could add something in its first step and take it away in its second. Whether the run goes on would then show where the other two moved that value.

`sort_by_key` has the statistical error of its comparisons, below 2^-40 for all of them together. `rotate` opens the offset once, under a mask that is 40 bits longer.

With `sort`, a statistical error remains. Keys have 40 + 2t bits, where t is log2(n) rounded up: equal keys would make the order not uniform, and happen with probability below 2^-40. Each comparison hides its value with 40 bits more than the value has, plus the bit length of the number of swaps (6 bits for 16 elements, 15 for 1024), so that all comparisons of a shuffle together also stay below 2^-40. One `Shuffle` is below 2^-39 in all. Several shuffles add up: 1000 of them are below 2^-29. `random_permutation`, `apply_permutation`, `apply_inverse`, `inverse` and `compose` each make one `Shuffle`. Moving data with a `Shuffle` adds nothing.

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

## Cost

With n elements and t = log2(n) rounded up:

- `sort` has t(t+1)/2 layers. Making a `Shuffle` takes 8 rounds per layer, and more above 4096 elements, because large layers are split.
- `waksman` has 2t - 1 layers for each player who gives bits. Making a `Shuffle` takes one private input and one square per switch, in 2 rounds and one more for each of these players (2 more for each further 65536 switches).
- `matrix`: making a `Shuffle` takes n² private inputs and n² squares for each of these players, in 3 rounds and one more for each of them (2 more for each further 65536 squares). `apply` and `undo` take n² multiplications per player and column, in one round per player and 131072 products. With matrix triples of dealers they take one opening per player instead, see [above](#matrix-triples-of-dealers).
- `reshare` needs one opened random number to make a `Shuffle`. Each `apply` or `undo` then takes 13 rounds and one multiplication per value, plus 3 multiplications and 320 random bits, for each part of up to 65536 values. The rest of this list is for `sort` and `waksman`.
- `apply` and `undo` take one round per layer (more when a layer has over 131072 products) and one multiplication per swap and column. `apply_both` does this twice.
- A secret permutation costs one new shuffle, two such moves and one opening.

Measured with three parties on one busy machine (test set 4, two players give bits, 4 CPUs in all, `open_check_gap 0`, no test switches, a first stock of material made before the timer starts). This is for making the `Shuffle`:

| n | method | layers | rounds | material | time |
|--|--|--|--|--|--|
| 16 | `sort` | 10 | 80 | 5,607 triples, 6,753 bits | 1.2 to 2.0 s |
| 16 | `waksman` | 14 | 4 | 98 squares, 98 input masks | 0.01 to 0.06 s |
| 128 | `sort` | 28 | 224 | 148,571 triples, 162,838 bits | 3.8 s |
| 128 | `waksman` | 26 | 4 | 1,538 squares, 1,538 input masks | 0.03 s |
| 1024 | `sort` | 55 | 440 | 2,719,119 triples, 2,852,748 bits | 33 s |
| 1024 | `waksman` | 38 | 4 | 18,434 squares, 18,434 input masks | 0.8 to 1.0 s |
| 16 | `matrix` | | 5 | 512 squares, 512 input masks | 0.03 to 0.12 s |
| 128 | `matrix` | | 5 | 32,768 squares, 32,768 input masks | 1.2 to 1.3 s |
| 16 | `stored` | 14 | 0 | 1 stored shuffle | 0.03 s |
| 128 | `stored` | 26 | 0 | 1 stored shuffle | 0.02 s |
| 1024 | `stored` | 38 | 0 | 1 stored shuffle | 0.03 to 0.14 s |

The lines for `stored` are for the online run. Moving one column then takes the rounds and triples of `waksman`. The offline run before it, with one shuffle and 20,000 triples, took 3 to 4 s for each of the three sizes.

The largest `matrix`, 512 rows with test set 1, took 19 rounds, 524,288 squares, 524,288 input masks and 38 s.

Moving one column takes 63, 1,471 or 24,063 triples with `sort`, and 98, 1,538 or 18,434 with `waksman`, in one round per layer. Making the material takes longer than using it, above all with two parties and FHE (test set 18): for 128 elements the run with `sort` took 12 minutes, 3 seconds of them for the shuffle.

What `matrix` saves and what it costs, for moving the data once. The first six lines are measured as above, the last six with two parties and FHE (test set 18) on the same machine, where the dealers' matrix triples are test triples from MySQL:

| n | columns | method | rounds | material | opened values | time |
|--|--|--|--|--|--|--|
| 16 | 1 | `matrix` | 2 | 512 triples | 1,024 | 0.02 s |
| 16 | 16 | `matrix` | 2 | 8,192 triples | 16,384 | 0.26 s |
| 16 | 16 | `waksman` | 14 | 1,568 triples | 3,136 | 0.13 s |
| 128 | 1 | `matrix` | 2 | 32,768 triples | 65,536 | 1.1 s |
| 128 | 16 | `matrix` | 4 | 524,288 triples | 1,048,576 | 14 s |
| 128 | 16 | `waksman` | 26 | 24,608 triples | 49,216 | 0.8 s |
| 16 | 1 | `matrix`, dealers | 2 | 2 matrix triples of 16 x 16 x 16 | 1,024 | 0.20 s |
| 16 | 16 | `matrix`, dealers | 2 | the same | 1,024 | 0.24 s |
| 128 | 1 | `matrix`, dealers | 2 | 2 matrix triples of 128 x 128 x 16 | 36,864 | 5.7 s |
| 128 | 16 | `matrix`, dealers | 2 | the same | 36,864 | 3.3 s |
| 16 | 16 | `waksman`, two parties | 14 | 1,568 triples | 3,136 | 0.10 s |
| 128 | 16 | `waksman`, two parties | 26 | 24,608 triples | 49,216 | 1.3 s |

So on one machine, where a round costs almost nothing, `waksman` moves data faster than both forms of `matrix` with 16 columns. Matrix triples save rounds and the triples that the players make themselves: the run for the line with 1,568 triples made a stock of 30,000 first, and took about 7 minutes in all. The count that `auto` uses for `dealers=True` is a count of values, not of time.

`Programs/bench_shuffle` measures this: `BENCH="16 matrix 16 1" ./compile.sh -O3 Programs/bench_shuffle`, then a run with `-min 100000,40000,100000`.

`sort_by_key` has the layers of `sort`, and `rotate` one layer per bit of the offset. Measured as above, for one column and keys of 32 bits:

| n | function | rounds | material | time |
|--|--|--|--|--|
| 16 | `sort_by_key` | 90 | 4,158 triples, 5,229 bits | 0.5 s |
| 16 | `rotate` | 7 | 69 triples, 44 bits | 0.2 s |
| 128 | `sort_by_key` | 252 | 105,912 triples, 133,861 bits | 2.1 s |
| 128 | `rotate` | 11 | 908 triples, 47 bits | 0.1 s |
| 1024 | `sort_by_key` | 495 | 1,876,914 triples, 2,358,174 bits | 21 s |
| 1024 | `rotate` | 15 | 10,261 triples, 50 bits | 0.7 s |

With Shamir sharing and three players (test set 1), on the same machine. "Move" is `apply` on one column:

| n | method | make: rounds, material | move: rounds, material |
|--|--|--|--|
| 16 | `sort` | 80; 5,607 triples, 6,753 bits | 10; 63 triples |
| 16 | `waksman` | 4; 98 squares, 98 input masks | 14; 98 triples |
| 16 | `reshare` | 1; 80 bits | 13; 19 triples, 320 bits |
| 128 | `sort` | 224; 148,571 triples, 162,838 bits | 28; 1,471 triples |
| 128 | `waksman` | 4; 1,538 squares, 1,538 input masks | 26; 1,538 triples |
| 128 | `reshare` | 1; 80 bits | 13; 131 triples, 320 bits |
| 1024 | `sort` | 440; 2,719,119 triples, 2,852,748 bits | 55; 24,063 triples |
| 1024 | `waksman` | 4; 18,434 squares, 18,434 input masks | 38; 18,434 triples |
| 1024 | `reshare` | 1; 80 bits | 13; 1,027 triples, 320 bits |

## The methods compared, and what MP-SPDZ has

For n elements with c columns, t = log2(n) rounded up, and g players who give control bits. "Rounds" and "multiplications" are for a new order and one move of the data.

| method | paper | players | rounds | multiplications | security |
|--|--|--|--|--|--|
| `sort` | sorting network: Batcher; Knuth, volume 3 | any number | 9·t(t+1)/2 | about 100 per swap to make the order, then c per swap; about n·t²/4 swaps | active, statistical error below 2^-39 |
| `waksman` | [Keller and Scholl 2014](https://eprint.iacr.org/2014/137), section 4.3 | any number; the first 31 must be enough | 2·g·t + 2 | (c + 1) per switch; about g·n·t switches | active, no statistical error |
| `stored` | as `waksman`, in an offline run | the same | online 2·g·t - g | online c per switch | the same, checked offline |
| `matrix` | permutation matrices, with ordinary triples | any number; the first 31 must be enough | 2·g + 3 | g·n²·(c + 1) | active, no statistical error |
| `matrix`, dealers | the same with matrix triples | 2, full threshold, one MAC key | 7 | g·n² | active, if the dealers are honest; no statistical error |
| `reshare` | [Laur, Willemson and Zhang 2011](https://eprint.iacr.org/2011/429), with tags | 3, Shamir, threshold 1 | 14 | c·n + 3 | active, one corrupt player, error below 2^-60 |
| MP-SPDZ `secure_shuffle` | [Keller and Scholl 2014](https://eprint.iacr.org/2014/137), section 4.3, or [Asharov et al. 2022](https://eprint.iacr.org/2022/1595), section 3.2, "where applicable" | depends on its protocol | not in its documentation | not in its documentation | "according to the security model" of its protocol |

"Active" holds as far as it does for the whole system: a cheater can stop the run, but learns nothing. A shuffle for three players with a check against cheaters is also in [Araki et al. 2021](https://doi.org/10.1145/3460120.3484560), for graph algorithms.

The line on MP-SPDZ is from its [documentation](https://mp-spdz.readthedocs.io/en/latest/Compiler.html), read on 2 January 2027. It also has `secure_permute` with an inverse, and sorts by key with radix sort ([2014/121](https://eprint.iacr.org/2014/121)), in O(n log n) multiplications for keys of a fixed length. Our `sort_by_key` needs O(n log² n) comparisons, so for many short keys radix sort is the better method.

### Measured against MP-SPDZ

**MP-SPDZ is much faster.** Both make a new order and move one column, on one server, with material made beforehand by a test dealer. The times are for the online part only, the middle of 7 runs. "10 ms delay" is the same with every network packet held back for 10 ms, as on a slow network, the middle of 3 runs on a busier server.

| players | n | FANNG | time | 10 ms delay | MP-SPDZ | time | 10 ms delay |
|--|--|--|--|--|--|--|--|
| 3, Shamir | 16 | `waksman` | 143 ms | 490 ms | Waksman | 3.3 ms | 225 ms |
| 3, Shamir | 128 | `waksman` | 249 ms | 875 ms | Waksman | 12 ms | 392 ms |
| 3, Shamir | 1024 | `waksman` | 2,216 ms | 4,324 ms | Waksman | 62 ms | 698 ms |
| 2, full threshold | 16 | `waksman` | 147 ms | 1,804 ms | Waksman | 4.3 ms | 521 ms |
| 2, full threshold | 128 | `waksman` | 236 ms | 3,178 ms | Waksman | 11 ms | 761 ms |
| 2, full threshold | 1024 | `waksman` | 2,068 ms | 9,235 ms | Waksman | 59 ms | 1,198 ms |
| 3, one may cheat | 16 | `reshare` | 74 ms | 389 ms | by pairs | 0.65 ms | 51 ms |
| 3, one may cheat | 128 | `reshare` | 86 ms | 402 ms | by pairs | 0.76 ms | 51 ms |
| 3, one may cheat | 1024 | `reshare` | 133 ms | 511 ms | by pairs | 2.5 ms | 53 ms |

- **On one server** MP-SPDZ is 21 to 43 times faster with the same Waksman networks, and 53 to 114 times with the method by pairs.
- **With the delay** it is 2 to 8 times faster with Waksman networks, and 8 to 10 times with the method by pairs.
- `sort` has no partner in MP-SPDZ. With three players it took 0.5 s for 16 elements and 11 s for 128.
- **The amount of data is similar for Waksman networks.** For 1024 elements FANNG sends 6.3 MB with three players and 2.8 MB with two, MP-SPDZ 7.5 MB and 2.7 MB. `reshare` sends about four times as much as MP-SPDZ's method by pairs: 0.77 MB against 0.20 MB. `sort` sends about 400 MB with three players.

Part of the difference is a choice: FANNG checks every opened value before the program goes on (`open_check_gap 0`), and takes its material from a stored batch that is erased before use. MP-SPDZ collects the checks for later. `reshare` checks after each of its three steps, MP-SPDZ once after the last. We did not measure how much each of these costs.

Used were MP-SPDZ v0.4.4 (`malicious-shamir-party.x`, `Player-Online.x -e` and `sy-rep-field-party.x`, with `sint.get_secure_shuffle` and `secure_permute`) and FANNG with every test switch off, on test sets 1 and 18. Primes had 128 or 129 bits. Each player had one thread for the shuffle, all channels were encrypted, and every result was checked. Making real material was not measured, nor was a real network.
