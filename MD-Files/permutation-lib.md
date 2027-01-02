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

**Shuffle.** Every element gets a secret random key. A sorting network (Batcher's, as Algorithm M in Knuth, The Art of Computer Programming, volume 3) sorts the keys. The secret result of each comparison says whether two elements change places. These swap bits are stored and move the data, in reverse order for `undo`. Nothing is opened except masked values inside comparisons and multiplications.

**Secret permutation.** The positions are shuffled with a new `Shuffle`, then opened. What the players see is a uniformly random order. The data is moved in the clear, before or after the same shuffle (Hamada et al. 2014, Asharov et al. 2022). Every call makes its own shuffle.

**Security.** A player who cheats learns nothing and is caught when opened values are checked before the program uses them. This is the case with `open_check_gap 0` in `src/config.h`, the default. If you raise the gap, this statement does not hold.

What remains is statistical. Keys have 40 + 2t bits, where t is log2(n) rounded up: equal keys would make the order not uniform, and happen with probability below 2^-40. Each comparison hides its value with 40 bits more than the value has, plus the bit length of the number of swaps (6 bits for 16 elements, 15 for 1024), so that all comparisons of a shuffle together also stay below 2^-40. One `Shuffle` is below 2^-39 in all. Several shuffles add up: 1000 of them are below 2^-29. `random_permutation`, `apply_permutation`, `apply_inverse`, `inverse` and `compose` each make one `Shuffle`. Moving data with a `Shuffle` adds nothing.

## Limits

- The prime must be long enough to compare the keys: 97 bits for 16 elements, 108 for 128 and 118 for 1024. A shorter prime is a compiler error, so the test sets with a 32-bit prime cannot use this library. The 128-bit primes of the other test sets allow up to 8192 elements.
- The place of the data must be known when compiling. To permute a row that is picked at run time, copy it to an `Array` first.
- Only in the main thread; in other threads it is a compiler error.
- Compiling takes about a minute for a shuffle of 1024 elements.

## Cost

With n elements the network has t(t+1)/2 layers, where t is log2(n) rounded up. Making a `Shuffle` takes 8 rounds per layer, and more above 4096 elements, because large layers are split. `apply` and `undo` take one round per layer (more when a layer has over 131072 products) and one multiplication per swap and column. `apply_both` does this twice. A secret permutation costs one new shuffle, two such moves and one opening.

Measured with three parties on one busy machine (test set 4, `open_check_gap 0`, no test switches, a first stock of material made before the timer starts):

| n | layers | rounds | triples | bits | time |
|--|--|--|--|--|--|
| 16 | 10 | 80 | 5,607 | 6,753 | 0.6 s |
| 128 | 28 | 224 | 148,571 | 162,838 | 2.9 s |
| 1024 | 55 | 440 | 2,719,119 | 2,852,748 | 33 s |

This is for making the `Shuffle`. Moving one column with it takes 63, 1,471 or 24,063 triples more. `apply_permutation` on one column takes 101, 281 or 551 rounds in all. Making the material takes longer than using it, above all with two parties and FHE (test set 18): for 128 elements the run took 12 minutes, 3 seconds of them for the shuffle.
