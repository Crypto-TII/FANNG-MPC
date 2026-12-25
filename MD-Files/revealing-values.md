# When are revealed values checked?

FANNG-MPC opens secret values during a run: when a program calls `reveal()`, and inside every multiplication. All opened values are checked with MACs or hashes. If a player changed one, the run stops.

**The check comes late.** The runtime checks after about 100,000 openings and at the end of a tape, not before each `reveal()`. A player who cheats is always caught, but can learn something first.

## Example

```python
x = sint(0)
y = sint(41)
print_ln("%s", (x * y).reveal())
```

The right answer is 0, and 0 says nothing about `y`. A player who changes its share inside the multiplication sees 42, and so learns `y`. The run stops afterwards, too late.

Players who follow the protocol learn nothing extra. Conversions from `sint` to `sbit` check before they open, since version 0.2.2.

## What to do

If a player may cheat, and the program reveals values that depend on multiplications, check after every opening. In `src/config.h`, set

```c
#define open_check_gap 0
```

and build again (`make clean`, then `make progs`). All players need the same value. With this setting the run in the example stops before the result is opened.

This makes programs slower, as every round of openings also runs a check. We have not measured by how much. A `reveal()` that always checks first is planned.
