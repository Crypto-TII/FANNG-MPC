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

`Shuffle(n, method, columns)` can make the order in three ways. The compiler prints the one it takes.

| method | how | needs |
|--|--|--|
| `'sort'` | a sorting network on secret random keys | a long prime, see [Limits](#limits) |
| `'waksman'` | enough players, so that one is honest, each give the secret control bits of a Waksman network | nothing: every test set works |
| `'reshare'` | each pair of three players moves the data in an order that the third does not know | Shamir sharing with three players and threshold one, and a prime of more than 80 bits (test set 1) |
| `'auto'` (default) | the cheapest one that the sharing allows | |

`auto` takes `reshare` if it can. If not, it counts opened values and random bits: 370 for each swap of `sort` and 3 for each swap of `waksman`, and for both 2 more for each column that is moved. Say with `columns` how many you will move in all; the default is 1. `waksman` has one network for each player who gives bits: t + 1 players for Shamir sharing with threshold t, all players for full threshold, a smallest qualified set for other sharings. So `auto` takes `waksman`, unless you move many columns. With two such players `sort` gets cheaper from 329 columns for 16 elements and 4028 for 128, and never for 1024. If the prime is too short for `sort`, `auto` takes `waksman`.

The functions for secret permutations below also have the argument `method`.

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

**Shuffle, method `reshare`** ([Laur, Willemson and Zhang 2011](https://eprint.iacr.org/2011/429)). Two players hold enough shares to know the secrets together: each secret is the sum of one part of each. Both move their parts in an order that comes from a key only these two know, and share them again between all three (instruction `RESHARE_PERM`). This is done for each of the three pairs. Every player misses one of the three orders, so nobody knows the whole one.

**Sort by a key.** The same sorting network as in `sort`, on the keys of the program. To keep equal keys in order, key k at place i becomes k·n + i, so that no two are equal. The network does the same steps for all keys, and nothing is opened except masked values.

**Rotation.** The offset is split into secret bits. Bit j decides if the data moves by 2^j places: one multiplication per value and bit.

**Secret permutation.** The positions are shuffled with a new `Shuffle`, then opened. What the players see is a uniformly random order. The data is moved in the clear, before or after the same shuffle (Hamada et al. 2014, Asharov et al. 2022). Every call makes its own shuffle.

**Security.** A player who cheats learns nothing and is caught when opened values are checked before the program uses them. This is the case with `open_check_gap 0` in `src/config.h`, the default. If you raise the gap, this statement does not hold.

With `waksman`, one of the players who give bits is honest, and its permutation is uniform and secret. So the whole order is uniform and secret, whatever the others choose. A cheater can give a value that is not 0 or 1. Every value b is checked before it is used: b² - b is opened, and the run stops with `User exception: a control bit is not 0 or 1` if it is not 0. For bits this is always 0 and says nothing. Any bits make a permutation, so nothing else has to be checked. There is no statistical error beyond the one of the check of opened values. The orders come from a 128-bit seed.

With `reshare`, new shares are random, so a player sees nothing of the data or of the order it misses. A cheater can share something else than it should. The shares of the two honest players still fit together, and the result is the right one plus values that the cheater chose without knowing the data. This is what the check must find:

- Before the first step, every value x gets a tag k·x, where k is a new secret random number of 80 bits.
- After every step the players open a new random number r, and then the sum of (tag - k·x)·r^i over all values. It is 0 if nobody cheated, so it says nothing about the data.
- A cheater passes only if it guesses k or if r hits a root: below (N + 1)·2^-80 for N values, so below 2^-60 for the three checks of a step with up to 2^17 values. Whether a wrong value is found does not depend on the data. The run stops with `User exception: a player changed the shuffled data`.

Comparing the values before and after, as sets, would not do. A cheater could exchange two values that it guesses, and the run would go on only if the guess is right. One check at the end would not do either. A cheater could add something in its first step and take it away in its second. Whether the run goes on would then show where the other two moved that value.

`sort_by_key` has the statistical error of its comparisons, below 2^-40 for all of them together. `rotate` opens the offset once, under a mask that is 40 bits longer.

With `sort`, a statistical error remains. Keys have 40 + 2t bits, where t is log2(n) rounded up: equal keys would make the order not uniform, and happen with probability below 2^-40. Each comparison hides its value with 40 bits more than the value has, plus the bit length of the number of swaps (6 bits for 16 elements, 15 for 1024), so that all comparisons of a shuffle together also stay below 2^-40. One `Shuffle` is below 2^-39 in all. Several shuffles add up: 1000 of them are below 2^-29. `random_permutation`, `apply_permutation`, `apply_inverse`, `inverse` and `compose` each make one `Shuffle`. Moving data with a `Shuffle` adds nothing.

## Limits

- The method `sort` needs a prime that is long enough to compare the keys: 97 bits for 16 elements, 108 for 128 and 118 for 1024. A shorter prime is a compiler error, so the test sets with a 32-bit prime can only use `waksman`. The 128-bit primes of the other test sets allow up to 8192 elements.
- The place of the data must be known when compiling. To permute a row that is picked at run time, copy it to an `Array` first.
- `sort_by_key` needs a prime of 107 + t + s bits for 64-bit keys, where t is log2(n) rounded up and s the bit length of the number of swaps. With a 128-bit prime this allows 256 keys of 64 bits; give `bits` for more.
- `rotate` needs a prime of 42 + t bits. A shorter one is a compiler error.
- Compile the program again for every `Data/SharingData.txt`. A run with another prime than the compiler saw stops with `User exception: the program was compiled for another prime`, because the checks depend on it.
- `reshare` moves at most 131072 rows. `auto` takes another method for more.
- `waksman` needs players 0 to 30 to be enough.
- Only in the main thread; in other threads it is a compiler error.
- Compiling takes about a minute for a shuffle of 1024 elements.

## Cost

With n elements and t = log2(n) rounded up:

- `sort` has t(t+1)/2 layers. Making a `Shuffle` takes 8 rounds per layer, and more above 4096 elements, because large layers are split.
- `waksman` has 2t - 1 layers for each player who gives bits. Making a `Shuffle` takes one private input and one square per switch, in 2 rounds and one more for each of these players (2 more for each further 131072 switches).
- `reshare` needs one opened random number to make a `Shuffle`. Each `apply` or `undo` then takes 13 rounds and one multiplication per value, plus 3 multiplications and 320 random bits, for each part of up to 65536 values. The rest of this list is for the other two.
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

Moving one column takes 63, 1,471 or 24,063 triples with `sort`, and 98, 1,538 or 18,434 with `waksman`, in one round per layer. Making the material takes longer than using it, above all with two parties and FHE (test set 18): for 128 elements the run with `sort` took 12 minutes, 3 seconds of them for the shuffle.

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
| `reshare` | [Laur, Willemson and Zhang 2011](https://eprint.iacr.org/2011/429), with tags | 3, Shamir, threshold 1 | 14 | c·n + 3 | active, one corrupt player, error below 2^-60 |
| MP-SPDZ `secure_shuffle` | [Keller and Scholl 2014](https://eprint.iacr.org/2014/137), section 4.3, or [Asharov et al. 2022](https://eprint.iacr.org/2022/1595), section 3.2, "where applicable" | depends on its protocol | not in its documentation | not in its documentation | "according to the security model" of its protocol |

"Active" holds as far as it does for the whole system: a cheater can stop the run, but learns nothing. A shuffle for three players with a check against cheaters is also in [Araki et al. 2021](https://doi.org/10.1145/3460120.3484560), for graph algorithms.

The line on MP-SPDZ is from its [documentation](https://mp-spdz.readthedocs.io/en/latest/Compiler.html), read on 2 January 2027. We have not measured it. It also has `secure_permute` with an inverse, and sorts by key with radix sort ([2014/121](https://eprint.iacr.org/2014/121)), in O(n log n) multiplications for keys of a fixed length. Our `sort_by_key` needs O(n log² n) comparisons, so for many short keys radix sort is the better method.
