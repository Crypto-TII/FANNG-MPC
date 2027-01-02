# Secret indexes and comparisons with distributed point functions (DPFs)

`Compiler/dpf_lib.py` reads a table at a secret place, writes to a secret place, and compares secret numbers. Each of these opens one masked number; most of the other work is local. All results are `sint`.

**This is experimental code, to test speed and viability. Do not rely on it to protect real data.** It is for **two players with full threshold** only (test set 18). The compiler refuses any other sharing, and so does `Player.x`.

## The functions
```python
from Compiler.dpf_lib import one_hot, lookup, write, equal, less_than
```

| Function | Result |
|---|---|
| `one_hot(x, n)` | a vector of 2^n `sint`: 1 at place x, else 0 |
| `lookup(table, x)` | `table[x]`. The table is a list of numbers, an `Array` of `cint`, or an `Array` of `sint` |
| `write(array, x, v)` | `array[x] = v` in an `Array` of `sint`. Nobody learns the place |
| `equal(x, y, k)` | 1 if x == y, else 0 |
| `less_than(x, y, k)` | 1 if x < y, else 0 |

- `x` and `y` can be vectors in `equal` and `less_than`. In `lookup`, `x` can be a vector if the table is a list with at most 1024 numbers.
- `equal` and `less_than` cut the numbers into digits of 4 bits. `digit=8` needs fewer products and more local work.

## Limits
- **The inputs must be in range. Otherwise bits of them can show.** An index x must have |x| < 2^n, where 2^n is the size of the table, rounded up to a power of two. For numbers, |x - y| < 2^k; if k is not given, it is `program.bit_length` (64 for large primes). `<` on `sint` has the same kind of rule.
- An index that is in range but behind the end of the table gives 0, and `write` then changes nothing.
- The prime needs n + 43 bits for an index, and k + 43 bits for a comparison, with k rounded up to whole digits: 107 bits for k = 64. The compiler checks it. The mask is always 40 bits longer than the number it hides.
- `write`, and a table at an address that the compiler does not know (a row `rows[i]`), work only in the main thread: they use memory that two threads would share. The compiler refuses them elsewhere.
- The mask gives 40 bits of statistical security for each opened number. The compiler refuses a program that sets `program.security` higher.
- A public table has at most 2^20 places. A secret one, in `lookup` or `write`, has at most 200,000.
- Every opened number passes its MAC check before the program uses it, unless you raise `open_check_gap` in `src/config.h`, see [revealing-values.md](revealing-values.md).

## Example
`Programs/my_lookup/my_lookup.mpc`:
```python
from Compiler.dpf_lib import lookup, write, less_than

squares = [j * j for j in range(16)]
x = sint(11)                      # the secret place
print_ln('%s', lookup(squares, x).reveal())          # 121

a = Array(16, sint)
a.assign_all(0)
write(a, x, sint(5))
print_ln('%s', lookup(a, x).reveal())                # 5
print_ln('%s', less_than(x, sint(12)).reveal())      # 1
```
In a container with test set 18 (`-e FANNG_SET=18`):
```bash
./compile.sh Programs/my_lookup
Scripts/run-online.sh Programs/my_lookup
```
The three results come at once. The run then goes on for some minutes (6 on our busy server), because it also sets up the offline phase, as every run without a batch on this set.

**The normal image is built in test mode, and then nothing is private here:** the switch `return_dpf_zero` in `src/config.h` is 1. The mask is zero, so the secret index itself is opened. Values and the work of the online phase are right.

## Real material
With the switch at 0, each use takes DPF items, which hide a random number, and one DPF mask. They come from a batch, see [offline-online.md](offline-online.md). `-mode all` cannot make them and stops.

| Use | DPF items | DPF masks | Products |
|---|---|---|---|
| public table of 2^n places | 1 of n bits | 1 | 0 |
| secret table of m places, or a write, 2^n >= m | 1 of n bits | 1 | m |
| `equal`, d digits of w bits | d of w bits | 1 | d - 1 |
| `less_than`, d digits of w bits | d of w bits | 1 | about 2d |

Build with every test switch at 0, as in [security-settings.md](security-settings.md#the-strict-image). For the program above, each player i runs:
```bash
./Player.x -mode offline -max 100,1,1 -dpfs 4:19 -dpf-masks 4 <i> Programs/my_lookup
./Player.x -mode online -batch <id> <i> Programs/my_lookup
```
An online run prints how much it used, as options for the next offline run.

There are two ways to make items:

| | The players make them | A dealer makes them |
|---|---|---|
| How | `-mode offline`, from random bits and triples | only the test dealer `Test/Mock-Material.x`. The converter makes none |
| Sizes | 1 to 10 bits | 1 to 20 bits |
| A player who cheats | the MAC check finds it before anything is stored | the MAC check of the online run finds it |
| Trust | nobody else | the dealer knows all secrets and the MAC key |
| One item of 4, 8, 10 bits | 562, 8,242, 32,818 bytes | 150, 218, 252 bytes |

- The players use 2^n - n - 1 triples and n random bits for an item of n bits, and 41 random bits for a mask.
- **Items of more than 10 bits are for tests only**, because only the test dealer makes them.
- The players compare numbers that belong to the items before they open anything with them. If they differ, the run stops. This finds mix-ups; the MAC check finds a player who cheats.
- An item is erased from the storage before it is used. After a failed check, throw away all items under the same MAC key, used or not. `Player.x` refuses them.

## Costs
Two players in one container with test set 18 (128-bit prime), with 12 of the 32 cores of a server. Every opened value is checked before it is used (the default). The table gives the median of five runs of `Programs/bench_dpf`, online, with dealer items and the batch stored in memory. Between runs, the times changed by less than a quarter. There is no network delay here: on a real network, add the rounds times the round trip.

| One operation | Time | Rounds | Triples | Random bits | DPF items |
|---|---|---|---|---|---|
| `less_than(x, y, 64)` | 1.4 ms | 6 | 27 | 0 | 16 of 4 bits |
| `x < y` on `sint` | 1.7 ms | 7 | 120 | 105 | 0 |
| `equal(x, y, 64)` | 0.9 ms | 5 | 15 | 0 | 16 of 4 bits |
| `x == y` on `sint` | 1.5 ms | 7 | 63 | 104 | 0 |
| public table of 256 with a DPF | 0.25 ms | 1 | 0 | 0 | 1 of 8 bits |
| public table of 256 from the bits of x | 2.8 ms | 11 | 271 | 48 | 0 |
| secret table of 256 with a DPF | 1.1 ms | 2 | 256 | 0 | 1 of 8 bits |
| secret table of 256 from the bits of x | 3.8 ms | 12 | 527 | 48 | 0 |
| write to 256 places with a DPF | 1.2 ms | 2 | 256 | 0 | 1 of 8 bits |
| write to 256 places from the bits of x | 4.0 ms | 12 | 527 | 48 | 0 |

"From the bits of x" means: cut x into bits, multiply them into a one-hot vector, then use it. Each operation with a DPF also takes one DPF mask.

- In a vector of 1000 pairs, one `less_than` takes 0.28 ms (`x < y`: 0.68 ms) and one `equal` 0.10 ms (`x == y`: 0.36 ms).
- With `digit=8`, `less_than` takes 2 to 4 times longer, because it goes through 256 places for each digit.
- **The offline phase does not get cheaper when the players make the items.** One `less_than` then takes 203 triples and 105 random bits in all; `x < y` takes 120 triples and as many bits. One `equal` takes 191 triples, `x == y` 63. A secret table of 256 takes about the same as without DPFs, 503 triples. What gets faster is the online phase.
- Material for 1000 `less_than`, made by the players, both on the same 8 cores: 12 minutes, against 7 minutes for 1000 `x < y`. One thread makes the items and everything they need.
- Stored material per player: 11.7 KB for one `less_than` with items of the players, 5.2 KB with items of a dealer, and 15.3 KB for `x < y`.

To repeat the online numbers, in a container of the image with every test switch at 0:
```bash
make -C Test Mock-Material.x
./compile.sh Programs/bench_dpf
./Test/Mock-Material.x -max 1520000,1,1150000 -dpfs 4:168000,8:42000,10:60 -dpf-masks 17000
./Player.x -mode online -batch <id> -mock-material <i> Programs/bench_dpf
```
The batch is stored where `Data/StorageConfig-P<i>.txt` says. On a slow disk, erasing the blocks takes most of the time.

## How it works
An item hides a random place r and gives each player a share, with its MAC, of f(v) for every v, without messages: f(v) is 1 if v = r and 0 otherwise. In **table form**, from the players, the item is the list of these shares. In **key form**, from a dealer, it is a tree of AES values ([Boyle, Gilboa, Ishai, 2016](https://eprint.iacr.org/2018/707)).

- **Index.** The players open C = x + r + 2^n (random bits). C tells almost nothing about x (the distance to uniform is at most 2^-40), and place j belongs to f(C - j mod 2^n).
- **Comparison.** They open C = x - y + 2^K + R, where the lowest K bits of R are d items of w bits, and the next one is a random bit t. For every digit c of C, the sum of f(v) for v > c says if c is smaller than the hidden digit, and f(c) says if they are equal. Products join the digits. This gives the borrow of C - R, and with it and t the sign of x - y.

No memory address depends on a secret in the evaluation of an item, and no branch of its tree does. The time of the arithmetic modulo p can still depend on its values.

Two instructions do this: `MASKDPF` adds the mask to a `sint` and gives a handle, and `EVALDPF` evaluates an item at a public place. Never open two numbers under one mask: their difference shows. A second place for the same item stops the program, but only after the opening.

## Tests
```bash
docker run --rm -e FANNG_SET=18 fanng-mpc:testmode Scripts/test-FullThreshold.sh   # test mode: values
docker run --rm -e FANNG_SET=18 fanng-mpc:strict Scripts/test-mock-material.sh     # items of the test dealer, right and wrong
docker run --rm -e FANNG_SET=18 fanng-mpc:strict Scripts/test-offline-online.sh    # items of the players
```
`Programs/test_dpf` compares every function with plain Python.
