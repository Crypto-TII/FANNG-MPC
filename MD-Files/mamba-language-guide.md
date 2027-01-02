# Writing programs for FANNG-MPC

For engineers who know Python and have [built the Docker image](../README.md#run-with-docker), but have never written an MPC program. Reading time: about 25 minutes.

In MPC (multi-party computation), several **players** compute together on values that none of them can see. A FANNG-MPC program says what they compute. You write it in MAMBA: Python 2 with extra types for secret values.

Every program below is in `Programs/guide_<topic>/`, and the output shown is from a real run with test set 1 (three players).

> The image is a test build. Most of its offline material is zero, so it protects nothing: never use it with secret data. See [Run with Docker](../README.md#run-with-docker); the [strict image](security-settings.md#the-strict-image) is a build without the test switches.

**Contents:** [First program](#1-the-first-program) · [Compile time and run time](#2-compile-time-and-run-time) · [Types](#3-types) · [Input and output](#4-input-and-output) · [Arithmetic and rounds](#5-arithmetic-comparisons-and-rounds) · [Choices](#6-choices) · [Loops](#7-loops) · [Arrays and memory](#8-arrays-matrices-memory) · [Vectors and timers](#9-vectors-and-timers) · [Fixed point](#10-fixed-point) · [Threads](#11-threads) · [Common mistakes](#12-common-mistakes)

## 1. The first program

A program is a file `Programs/<name>/<name>.mpc`. This is `guide_first`:

```python
a = sint(6)
b = sint(7)
c = a * b
print_ln('6 * 7 = %s', c.reveal())
```

`sint` is a secret integer. `reveal()` opens it: the players exchange what they hold, and all of them learn the value. Only a revealed value can be printed.

Start a container from the root folder of the repository. The option `-v` lets the container read your `Programs/` folder, so you can edit on your own machine:

```bash
docker run --rm -it -e FANNG_SET=1 -v "$PWD/Programs:/programs:ro" fanng-mpc:testmode
```

On your own machine, write your program in the file `Programs/hello/hello.mpc`. Then, in the container:

```bash
cp -r /programs/hello Programs/
./compile.sh Programs/hello
rm -f Scripts/logs/*
Scripts/run-online.sh Programs/hello
```

`run-online.sh` starts all players in this container. Everything player `i` writes goes to `Scripts/logs/<i>`. A new run adds to these files, so delete them first. Only player 0 prints the text of `print_ln`. To see the part that matters:

```bash
sed -n '/Starting online phase/,/^Sent/p' Scripts/logs/0
```

Between messages about threads, it shows:

```
6 * 7 = 42
Sent 3 elements in 2 rounds
```

The last line is the price of the program; [section 5](#5-arithmetic-comparisons-and-rounds) explains it.

A number written in the program, like the 6 above, is not a secret: every player has the program. Real secrets come in as [input](#4-input-and-output).

## 2. Compile time and run time

This is the one idea to keep in mind. `compile.sh` **runs your file as a Python program**. `a * b` does not multiply anything: it writes a multiply instruction into the compiled program and returns a name for the future result. The players run those instructions later.

- What Python itself does (`for`, `if`, lists, function calls) happens once, while compiling.
- What must happen while the players run needs the functions of MAMBA (`for_range`, `if_then`, `Array`).

So you can build programs with normal Python functions and lists, but Python cannot look at a value: at compile time there is none yet.

## 3. Types

| Type | Secret? | Holds | `reveal()` gives |
|---|---|---|---|
| `cint` | no | integer modulo the prime of the test set; comparisons are right for 64-bit numbers only | |
| `regint` | no | 64-bit integer, wraps around; loop counters and array positions | |
| `sint` | yes | integer modulo the prime | `cint` |
| `sregint` | yes | 64-bit integer, wraps around | `regint` |
| `sbit` | yes | one bit | `regint` |
| `sfix` | yes | [fixed point](#10-fixed-point) number, stored in one `sint` | `cfix` |
| `sfloat` | yes | floating point number, stored in five `sint` | `cfloat` |

Start with `sint` and `sfix`. `sregint` and `sbit` are computed with binary circuits: use them for work on bits. `sfloat` works, but it is slow (see the table in [section 5](#5-arithmetic-comparisons-and-rounds)).

From `guide_types`:

```python
c = cint(5)
r = regint(5)
s = sint(5)
t = sregint(5)
b = sbit(1)
x = sfix(1.5)
y = sfloat(1.5)

print_ln('cint     5 - 7       = %s', c - 7)
print_ln('regint   5 / 2       = %s', r / 2)
print_ln('sint     5 * 5 + 5   = %s', (s * s + c).reveal())
print_ln('sregint  5 * 5 - 5   = %s', (t * t - r).reveal())
print_ln('sbit     1 and not 1 = %s', (b & ~b).reveal())
print_ln('sfix     1.5 * 1.5   = %s', (x * x).reveal())
print_ln('sfloat   1.5 * 1.5   = %s', (y * y).reveal())

print_ln('sint to sregint: %s', sregint(s).reveal())
print_ln('sregint to sint: %s', sint(t).reveal())
print_ln('sbit to sint:    %s', sint(b).reveal())
print_ln('sint to sbit:    %s', sbit(s == 5).reveal())
print_ln('sint to sfix:    %s', sfix.load_sint(s).reveal())
print_ln('sfix plus sint:  %s', (x + s).reveal())
```

```
cint     5 - 7       = -2
regint   5 / 2       = 2
sint     5 * 5 + 5   = 30
sregint  5 * 5 - 5   = 20
sbit     1 and not 1 = 0
sfix     1.5 * 1.5   = 2.25
sfloat   1.5 * 1.5   = 2.25
sint to sregint: 5
sregint to sint: 5
sbit to sint:    1
sint to sbit:    1
sint to sfix:    5
sfix plus sint:  6.5
```

A clear and a secret value together give a secret value.

**Conversions do not check the value.** It must fit, or the result is wrong and the secret can leak:
- `sint` to `sregint`: a signed 64-bit number.
- `sint` to `sbit`: exactly 0 or 1, for example the result of a comparison.

`sfix(s)` with an `sint` does not convert: it takes `s` as the raw stored number, so `sfix(sint(5))` is 0.00000477. Use `sfix.load_sint(s)`.

## 4. Input and output

From `guide_io`:

```python
sfix.set_precision(12, 41)  # decimal input has 12 bits after the point
cfix.set_precision(12, 41)

open_channel_with_return(0)                  # channel 0: standard input and output
n = cint.public_input()                      # every player gives the same number
a = sint.get_private_input_from(0)           # only player 0 gives this one
b = sint.get_private_input_from(1)           # only player 1
rate = sfix(sint.get_private_input_from(0))  # a decimal number of player 0

total = a + b + n
print_ln('total = %s', total.reveal())
print_ln('rate * total = %s', (rate * total).reveal())
print_str('only player 0 sees a * b: ')
(a * b).reveal_to(0)
print_ln()
close_channel(0)
```

By default, channel 0 is the standard input and output of `Player.x`. Each player reads only its own numbers, separated by spaces, in the order of the program. Here player 0 gives `10 20 1.5`, player 1 gives `10 22` and player 2 gives `10`.

`run-online.sh` gives the players no input, so start them yourself, each with its own file:

```bash
./compile.sh Programs/guide_io
mkdir -p Scripts/logs
rm -f Scripts/logs/*
for i in 0 1 2; do
    ./Player.x $i Programs/guide_io < Programs/guide_io/input-P$i.txt > Scripts/logs/$i 2>&1 &
done
wait
```

Player 0 then has in its log:

```
total = 52
rate * total = 78
only player 0 sees a * b: 440
```

- `reveal()` opens a value to everybody, `reveal_to(i)` only to player `i`.
- **A public result says something about the inputs.** Here player 0 knows `a` and `n`, so from `total` it can work out `b`. MPC does not prevent that: reveal only what everybody may know.
- **Public input** must be the same for all players, otherwise they stop.
- **Integers** go up to 2147483647 (2^31 - 1). A larger one stops the player with the message `stoi`.
- **Decimals** need a point (`3.0`, not `3`). They are read with 12 bits after the point, whatever the precision of `sfix` is, so set that precision to 12 as above.
- `sfix` has no `reveal_to`. `x.v.reveal_to(0)` gives player 0 the stored integer, which is the value times 2^12 at this precision.
- `sint.get_private_input_from(0, size=100)` reads 100 numbers into one [vector](#9-vectors-and-timers).

Other channels are files in `Data/` or a database: see [input-output.md](input-output.md).

## 5. Arithmetic, comparisons and rounds

From `guide_rounds`:

```python
a = sint(13)
b = sint(4)

print_ln('a + b, a - b, a * b: %s %s %s', (a + b).reveal(), (a - b).reveal(), (a * b).reveal())
print_ln('a ** 3: %s', (a ** 3).reveal())
print_ln('a << 1, a >> 1, a mod 8: %s %s %s', (a << 1).reveal(), (a >> 1).reveal(), (a % 8).reveal())
print_ln('a < b, a >= b, a == 13: %s %s %s', (a < b).reveal(), (a >= b).reveal(), (a == 13).reveal())

# a comparison gives a secret 0 or 1, and you can calculate with it
print_ln('how many are above 3: %s', ((a > 3) + (b > 3)).reveal())
```

```
a + b, a - b, a * b: 17 9 52
a ** 3: 2197
a << 1, a >> 1, a mod 8: 26 6 5
a < b, a >= b, a == 13: 0 1 1
how many are above 3: 2
```

- `%` works only with powers of two.
- `/` on `sint` is division modulo the prime. It is right only when nothing is left over: `sint(12) / 4` is 3, but `sint(7) / 2` is a number with 39 digits. Use `sfix` for real division.

**What costs time.** The players must talk to each other when they open a value. One exchange of messages is a **round**, and each round takes at least the travel time of the network. `Sent 3 elements in 2 rounds` in the first program is one round for the multiplication (two values) and one for `reveal()`.

These numbers come from programs with one operation each, with test set 1 and without the final `reveal()`:

| Operation | Rounds | Values opened |
|---|---|---|
| `sint` + `sint`, `sint` * number, `sint` + number | 0 | 0 |
| `reveal()` | 1 | 1 |
| `sint` * `sint` | 1 | 2 |
| `sint` >> 3 | 3 | 5 |
| `sint` == `sint` | 7 | 127 |
| `sint` < `sint` | 7 | 241 |
| `sfix` * `sfix` | 2 | 3 |
| `sfix` < `sfix` | 7 | 145 |
| `sfix` / 3 | 12 | 248 |
| `sfix` / `sfix` | 36 | 815 |
| `sfloat` * `sfloat` | 29 | 657 |
| `sfloat` + `sfloat` | 63 | 1126 |
| `reveal()` of an `sfloat` | 9 | 140 |

So additions are free and comparisons and divisions are expensive. The `Sent` line does not count the work of `sregint`, `sbit` and conversions.

Operations that do not depend on each other share a round, if no loop, branch or memory access is between them. `x * y * z * w` takes 3 rounds, `(x * y) * (z * w)` only 2.

**Keep values in range.** Comparisons, `>>` and `%` on `sint` work on 64-bit numbers: the values and their difference must lie between -2^63 and 2^63. Outside that range the result is wrong, and the secret can leak: `sint(2**70) < 1` gives -63, not even 0 or 1. There is no error message. The compiler prints the size it uses (`Default bit length: 64`; it is smaller for primes below 88 bits). If your values are small, `program.set_bit_length(32)` at the top makes comparisons cheaper: 115 values instead of 241.

## 6. Choices

From `guide_choice`:

```python
# A clear condition: the players run one branch
n = regint(3)
x = MemValue(sint(0))
if_then(n > 2)
x.write(10)
else_then()
x.write(20)
end_if()
print_ln('x = %s', x.reveal())

# A secret condition: both values exist, a secret bit picks one
a = sint(8)
b = sint(5)
larger = (a > b).if_else(a, b)
print_ln('larger = %s', larger.reveal())
low, high = (a > b).cond_swap(a, b)
print_ln('sorted = %s %s', low.reveal(), high.reveal())
```

```
x = 10
larger = 8
sorted = 5 8
```

**A secret cannot decide a branch.** Everybody sees which branch the players run, so that would reveal the condition. `if_then` takes only clear values. For a secret condition, compute both results and let the bit choose: `bit.if_else(p, q)` is `bit * (p - q) + q`, one multiplication.

The comparison of two `sregint` gives an `sbit`, which has no `if_else`. Convert it first: `sint(s > t).if_else(p, q)`.

`MemValue` is a variable in the memory of the players. You need it whenever a branch or a loop changes a value that you use afterwards. Use `x.write(v)` to set it, `x.iadd(v)` to add, and `x.read()` to get a normal value.

## 7. Loops

From `guide_loops`:

```python
total = MemValue(sint(0))
@for_range(5)
def body(i):
    total.write(total + i * i)
print_ln('0 + 1 + 4 + 9 + 16 = %s', total.reveal())

@for_range(10, 0, -4)
def body(i):
    print_ln('for_range: i = %s', i)

x = MemValue(regint(1))
@do_while
def body():
    x.write(x * 3)
    return x < 100
print_ln('first power of 3 above 100: %s', x)

for i in range(3):
    print_ln('Python loop: copy %s of this line', i)
```

```
0 + 1 + 4 + 9 + 16 = 30
for_range: i = 10
for_range: i = 6
for_range: i = 2
first power of 3 above 100: 243
Python loop: copy 0 of this line
Python loop: copy 1 of this line
Python loop: copy 2 of this line
```

`@for_range(start, stop, step)` runs the function below it at once, in a loop of the players; `i` is a `regint`. `@do_while` repeats as long as the function returns something other than 0. That condition must be clear: the number of steps is public.

A Python `for` runs while compiling, so its body is written into the program once per step. Filling an array of 1000 values gives 2001 lines of assembly with a Python loop and 19 with `for_range`. Long Python loops make compiling slow and the program large. Short ones are useful, because their steps can share rounds.

## 8. Arrays, matrices, memory

From `guide_arrays`:

```python
a = Array(4, sint)
a.assign([5, 6, 7, 8])
print_ln('a[1] = %s, sum = %s', a[1].reveal(), sum(a).reveal())

@for_range(len(a))
def body(i):
    a[i] = a[i] * 10
print_ln('a = %s', [x.reveal() for x in a])

m = Matrix(2, 3, sint)
@for_range(2)
def row(i):
    @for_range(3)
    def column(j):
        m[i][j] = 10 * i + j
print_ln('m[1][2] = %s', m[1][2].reveal())

w = Array(2, sfix)
w[0] = 1.5
w[1] = w[0] + 1
print_ln('w[1] = %s', w[1].reveal())

# A secret index: touch every element, keep one
i = sint(2)
picked = sum((i == j) * a[j] for j in range(len(a)))
print_ln('a[secret 2] = %s', picked.reveal())
```

```
a[1] = 6, sum = 26
a = [50, 60, 70, 80]
m[1][2] = 12
w[1] = 2.5
a[secret 2] = 70
```

- An `Array` or `Matrix` lies in the memory of the players, so a loop counter can be its index. A Python list cannot do that.
- The size must be known when compiling. `sbit` has no arrays.
- An index that is known only at run time is **not checked**: past the end it reads or overwrites the values next to the array.
- An index cannot be secret, because everybody sees which place is read. The last lines show the way round: compare with every index. For two players with full threshold, [dpf.md](dpf.md) has faster lookups and writes at a secret index (experimental).
- `a.address` is the place of the first element, and `sint.load_mem(address)` and `x.store_in_mem(address)` read and write directly. You need them for vectors.

## 9. Vectors and timers

A vector is one value that holds many numbers. One instruction then works on all of them, in **one round**. From `guide_vectors`:

```python
n = 1000
a = Array(n, sint)
b = Array(n, sint)
@for_range(n)
def body(i):
    a[i] = i

start_timer(1)
@for_range(n)
def body(i):
    b[i] = a[i] * a[i]
stop_timer(1)
print_ln()
print_ln('loop:   b[999] = %s', b[999].reveal())

b.assign_all(0)
start_timer(2)
v = sint.load_mem(a.address, size=n)
w = v * v
w.store_in_mem(b.address)
stop_timer(2)
print_ln()
print_ln('vector: b[999] = %s', b[999].reveal())
```

```
{"timer":1,
  "time":{"seconds":0.098982,"ms":98.9818}
}
loop:   b[999] = 998001
{"timer":2,
  "time":{"seconds":0.004277,"ms":4.2766}
}
vector: b[999] = 998001
Sent 4002 elements in 1003 rounds
```

(The timers also print the marks `<b3m4>`, left out here.)

Both parts open the same number of values. The loop needs 1000 rounds, the vector 1; the other two are the `reveal()` calls. On one machine that was 0.1 to 0.2 seconds against 0.004 to 0.006. With 10 milliseconds between the players, 1000 rounds take at least 10 seconds.

- `sint(0, size=n)`, `sfix(1.5, size=n)` and `load_mem(address, size=n)` make vectors. Arithmetic, comparisons and `reveal()` work on them as on single values.
- Two vectors must have the same size, and a vector with a single `sint` does not work. A plain number does: `v * 2 + 1`.
- Do not use `v[0]` to get one element: it can stand for the whole vector. Store the vector in an `Array` and index that.
- The address of a vector must be known when compiling. It cannot depend on a loop counter.

`start_timer(k)` and `stop_timer(k)` measure what is between them; `k` is a number from 0 to 99. For large vectors, see [open-huge-vectors-workaround.md](open-huge-vectors-workaround.md).

## 10. Fixed point

From `guide_fixed`:

```python
x = sfix(1.5)
y = sfix(2.25)
print_ln('x * y = %s', (x * y).reveal())
print_ln('x - y = %s', (x - y).reveal())
print_ln('x < y = %s', (x < y).reveal())
print_ln('1 / 3 = %s', (sfix(1) / 3).reveal())

z = sfix(2000)
print_ln('2000 * 2000 = %s', (z * z).reveal())
```

```
x * y = 3.375
x - y = -0.75
x < y = 1
1 / 3 = 0.333333
2000 * 2000 = 1.90285e+06
```

The last line is **wrong**, with no error message. An `sfix` is an integer divided by 2^f, and the integer has `k` bits. The default is `f = 20`, `k = 41`: values must lie between -2^20 and 2^20 (about one million), in steps of 2^-20 (about 0.000001). 4,000,000 does not fit. As with integers, a value out of range can also leak.

Set the precision once, at the top of the program, and for both types:

```python
sfix.set_precision(12, 41)
cfix.set_precision(12, 41)
```

| Precision `(f, k)` | Largest value | Step | `2000 * 2000` | `1 / 3` |
|---|---|---|---|---|
| `(20, 41)`, the default | 2^20 = 1,048,576 | 2^-20 | wrong | 0.333333 |
| `(12, 41)`, as the neural networks use | 2^28 = 268,435,456 | 2^-12 | 4e+06 | 0.33325 to 0.33374 |

- The largest value is 2^(k - f - 1). A larger `k` needs a larger prime: with the 129-bit prime of test set 1, `k` can be at most 43. Above that, the compiler stops with `Inadequate bit length 129 for prime`.
- Results of `*` and `/` are rounded in a random way, so the last digit can change from run to run. Do not test them for equality; test that the difference is small.

### Constants and the size of the prime
The compiler works out the prime size your constants need and writes it into the program. A constant `c` needs a prime larger than `2|c|`; constants built from the prime itself (for example in `rabbit_lib`) need the size of the prime in `Data/SharingData.txt` at compile time. Truncations, comparisons and equality tests of `k`-bit values hide them with `kappa` extra random bits and need a prime of `k + kappa + 2` bits (`2k + kappa + 2` for a product of two `sfix` values). If the prime in `Data/SharingData.txt` is too small, the compiler stops with `Inadequate bit length ... for prime`; `Player.x` checks again and stops with `Tape requires prime of bit length ...`. Then use smaller constants, smaller `k` or `kappa`, or a larger prime.

## 11. Threads

Threads run parts of a program at the same time. From `guide_threads`:

```python
n = 1000
parts = 4
size = n / parts
a = Array(n, sint)
b = Array(n, sint)
@for_range(n)
def body(i):
    a[i] = i

def square_part():
    first = get_arg() * size
    @for_range(first, first + size)
    def body(i):
        b[i] = a[i] * a[i]

tape = program.new_tape(square_part)
threads = [program.run_tape(tape, part) for part in range(parts)]
for t in threads:
    program.join_tape(t)
print_ln('b[3] = %s, b[999] = %s', b[3].reveal(), b[999].reveal())
```

```
b[3] = 9, b[999] = 998001
```

`new_tape` compiles the function once. `run_tape(tape, x)` starts it in a new thread, where `get_arg()` returns `x`. `join_tape` waits until it ends. Each thread prints its own `Sent` line: here 250 rounds each, at the same time.

- Threads share memory and nothing else. Pass values through an `Array`, not through variables.
- A thread cannot write to a place that is fixed when compiling, such as `b[0]` or a `MemValue`: all threads run the same code and would overwrite each other. Use an array and an index that depends on `get_arg()`.
- Only the main program can start threads.

`@for_range_multithread(4, 1, n)` above a function `body(i)` does all of this for a simple loop, with 4 threads. Try a vector first: it often saves more.

## 12. Common mistakes

**With an error message.** The first group appears when compiling, the last three when running.

| Message | Cause | Do this |
|---|---|---|
| `Cannot convert '<class 'Compiler.types.sint'>' to integer` | A secret in `if_then` or as an index | `if_else`, or compare with every index ([6](#6-choices), [8](#8-arrays-matrices-memory)) |
| `('Cannot print secret value:', s0)` | `print_ln` of a secret | `x.reveal()`, if everybody may know it |
| `UnboundLocalError: local variable 'x' referenced before assignment` | `x += i` in the function of a loop | `x = MemValue(sint(0))`, then `x.iadd(i)` |
| `Warning: read before write at register s1` | A value made inside a branch or loop is used after it | `MemValue` or an `Array` |
| `TypeError: list indices must be integers, not regint` | A loop counter as index of a Python list | `Array` |
| `Different vector sizes of operands` | A vector with a vector of another size, or with one `sint` | The same `size=` for both |
| `Cannot find r5 in VARS` | A vector at an address that depends on a loop counter or `get_arg()` | A fixed address, or single values |
| `Modulo only implemented for powers of two.` | `a % 3` | `%` with 2, 4, 8, ... only |
| `Unclosed if/else blocks` | `end_if()` is missing | Add it |
| `Inadequate bit length 129 for prime, program requires 162 bits` | `sfix` precision too large for the prime | A smaller `k` ([10](#10-fixed-point)) |
| `Direct memory writing prevented` | A thread writes to a fixed place | An index that depends on `get_arg()` |
| `Register from other tape` | A thread uses a variable of the main program | Pass it through an `Array` |
| `input channel 0 is not open` | Input without `open_channel_with_return(0)` | Open it first |
| `Invalid number format: ...` | The player got no input, or text | Give each player all its numbers |
| `The players inputs were inconsisent in the IO input routines` | Different public input | The same number for every player |

When one player stops, the others stop too, with `Receiving error`. Look in all the files of `Scripts/logs/` for the first cause.

**Without an error message.** The program runs and the result is wrong:

| You wrote | What happens | Do this |
|---|---|---|
| `if a > b:` | Python takes the branch **always**: the comparison is an object, and objects are true | `if_then` or `if_else` |
| `x and y`, `not x`, `a < b < c`, `max(x, y)`, `min(x, y)` | The same reason: `max(sint(5), sint(1))` gives 1 | `x * y` for secret bits, `1 - x`, `if_else` |
| `sint(7) / 2` | Division modulo the prime | `sfix`, or `>>` for powers of two |
| `sfix(s)` with `s` an `sint` | Takes `s` as the raw number | `sfix.load_sint(s)` |
| A value out of range | A wrong result; the secret can leak | Check the largest value you can get ([5](#5-arithmetic-comparisons-and-rounds), [10](#10-fixed-point)) |

## 13. Where to go next

- [matrix_lib.md](matrix_lib.md): matrices, convolutions, fully connected layers.
- [folding_lib.md](folding_lib.md): pooling, normalisation, softmax.
- [relu-lib.md](relu-lib.md): ReLU and faster comparisons.
- [mpc-graph-lib.md](mpc-graph-lib.md): shortest paths in graphs.
- [permutation-lib.md](permutation-lib.md): shuffle, permute and sort in an order that stays secret.
- [dpf.md](dpf.md): table lookup, array write and comparisons with secret indexes, for two players.
- [revealing-values.md](revealing-values.md): when opened values are checked, and why inputs must be tested for their range.
- [oblivios_nn.md](oblivios_nn.md): build a private neural network. Then run one: [LeNet](lenet-step-by-step-guide.md), [pruned ResNet](pruned-resnet-step-by-step-guide.md).
- [offline-online.md](offline-online.md): make the offline material in one run and use it in another.
- The test programs in `Programs/test_*` show most functions in use. The functions themselves are in `Compiler/types.py` and `Compiler/library.py`.
