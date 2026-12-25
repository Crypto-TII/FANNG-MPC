# When are opened values checked?

During a run, the players open values. Some are results, from `reveal()` and `reveal_to()`. Most are masked secrets, inside multiplications, comparisons, truncations (every `sfix` multiplication has one) and conversions. All of them are checked with MACs or hashes. If a player changed one, the run stops when the check runs.

**In a program, the check comes late.** The runtime checks after about 100,000 openings and at the end of a tape. It does not check before each `reveal()`, comparison or truncation. A player who cheats is caught by the check, but can learn a secret first. Players who follow the protocol learn nothing extra.

## Example

```python
x = sint(0)
y = sint(41)
print_ln("%s", (x * y).reveal())
```

The right answer is 0, and 0 says nothing about `y`. A player who adds 1 to its share of the masked `x` inside the multiplication sees 41, and so learns `y`. The run stops afterwards, too late.

A program without `reveal()` has the same problem. A comparison hides its input with a random mask that is only as long as the input should be, plus 40 bits. A player who adds a very large number inside the multiplication before it pushes the secret above the mask.

## What is safe without a change

Conversions from `sint` to `sbit` and to `sregint`, since version 0.2.2. Before they open a value that could show the secret, they check everything their thread has opened. A thread also checks before it starts a new one.

## What to do if a player may cheat

Check after every opening. In `src/config.h`, set

```c
#define open_check_gap 0
```

and build again (`make clean`, then `make progs`). All players need the same value. With this setting the run stops before the secret is shown, in the example and in a comparison.

This makes programs slower, as every round of openings also runs a check. We have not measured by how much. Checks that run by themselves before such openings are planned.

## What no check finds

A cheating player can enter any number as its own input. The checks accept it, but a very large input works like the large number in the comparison above: it can push another player's secret above the mask. If a player may cheat, make sure in the program that its inputs are in range, for example by entering them bit by bit and testing that each one is a bit.
