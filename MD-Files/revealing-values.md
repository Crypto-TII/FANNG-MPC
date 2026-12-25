# When are opened values checked?

During a run, the players open values. Some are results, from `reveal()` and `reveal_to()`. Most are masked secrets, inside multiplications, comparisons, truncations (every `sfix` multiplication has one) and conversions. All of them are checked with MACs or hashes. If a player changed one, the run stops.

**Since version 0.2.2 the check comes before the program uses the value.** The run opens a value, checks it, and only then goes on. A player who changes an opened value is caught before it can learn anything from a later opening.

Before 0.2.2 the check came late: after about 100,000 openings and at the end of a tape. A cheating player could change an opened value and read a secret from a later opening, before the check ran. The example below shows how.

## Example

```python
x = sint(0)
y = sint(41)
print_ln("%s", (x * y).reveal())
```

The right answer is 0, and 0 says nothing about `y`. With the late check, a player who added 1 to its share of the masked `x` inside the multiplication saw 41, and so learned `y`; the run stopped afterwards, too late. A program without `reveal()` had the same problem: a comparison hides its input with a mask only as long as the input should be, plus 40 bits, and a player who added a very large number inside the multiplication pushed the secret above the mask. With the check before each opening, the run now stops before the secret is shown.

## The cost, and the setting

The check runs after every opening, so a program does more small checks than before. We measured 400 operations with two players and full threshold: a comparison went from 1055 ms to 1072 ms, a bare multiplication from 0.54 ms to 1.79 ms. Both players ran on one machine. Over a real network each check also costs extra messages, so expect more; we did not measure that.

The setting is in `src/config.h`:

```c
#define open_check_gap 0   // check every opening (the secure default)
```

Raise it only if every player is trusted to follow the protocol and you want the old speed: the value is the number of openings between checks. All players need the same value, and the build must be repeated (`make clean`, then `make progs`).

## What no check finds

A cheating player can enter any number as its own input. The checks accept it, but a very large input works like the large number in the comparison above: it can push another player's secret above the mask. If a player may cheat, make sure in the program that its inputs are in range, for example by entering them bit by bit and testing that each one is a bit.
