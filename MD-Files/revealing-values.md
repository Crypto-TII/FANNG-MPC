# When are opened values checked?

During a run, the players open values. `reveal()` opens a result to all players. `reveal_to()` opens it under a mask that only the chosen player can remove. Most other opened values are masked secrets, inside multiplications, comparisons, truncations (every `sfix` multiplication has one) and conversions. All of them are checked with MACs or hashes. If a player changed one, the run stops.

**Since version 0.2.2 the check comes before the program uses the value.** The run opens a value, checks it, and only then goes on. A player who changes an opened value is caught before it can learn anything from a later opening.

Before 0.2.2 the check came late: after about 100,000 opened values and at the end of a tape. A cheating player could change an opened value and read a secret from a later opening, before the check ran. The example below shows how.

> **Turn testing mode off before you use secret data.** By default `src/config.h` is set for tests: triples, daBits and other shares are all zero, and one garbled circuit is used again and again. Then there is no mask, and a multiplication shows its inputs to all players. Set `return_share_zero`, `return_triple_zero`, `return_dabit_zero`, `return_dpf_zero` and `reuse_circuit_zero` to 0, and also `ignore_share_db_count`, `ignore_dabit_db_count` and `ignore_triple_db_count`, so that stored material is used only once. Then build again.

## Example

```python
x = sint.get_private_input_from(0)
y = sint.get_private_input_from(1)
print_ln("%s", (x * y).reveal())
```

Say `x` is 0 and `y` is 41. The right answer is 0, and 0 says nothing about `y`. With full threshold and the late check, a player who added 1 to its share of the masked `x` inside the multiplication saw 41, and so learned `y`. The run stopped afterwards, too late.

A program without `reveal()` had the same problem. A comparison hides its input with a mask that is only a little longer than the input should be (40 bits by default). A player who added a very large number inside the multiplication before it pushed the secret above the mask. With the check before each use, the run now stops before the secret is shown.

## The cost, and the setting

One check covers all values that are opened in the same round, so vectorized code pays less. With full threshold a check adds five message exchanges, otherwise one.

We measured 400 operations, one after another, with two players and full threshold. One comparison went from 1055 ms to 1072 ms, one bare multiplication from 0.54 ms to 1.79 ms. Both players ran on one machine. Over a real network the extra messages cost more; we did not measure that.

The setting is in `src/config.h`:

```c
#define open_check_gap 0   // check every opening (the secure default)
```

Raise it only if every player is trusted to follow the protocol. The value is how many opened values a thread may collect before the next check. `reveal_to()`, conversions from `sint`, openings of 100,000 values or more, and the start of a new tape are always checked at once. All players need the same value, and each must build again with `make progs`.

## What no check finds: values out of range

The checks do not test ranges. These values can show a secret to other players, also when nobody cheats:

- a value that is too large for a comparison, a truncation or a conversion to `sregint`: it can stick out above the mask;
- a value that is not 0 or 1 in a conversion to `sbit`.

This holds for inputs and for computed values. A cheating player can enter any number as its own input, and nothing in the runtime stops it. So the program must test inputs before it uses them. For example, enter an input as bits, open `b*(b-1)` for every bit `b`, and call `crash()` if one of them is not 0. Use few enough bits that later results, such as products, stay in range too.
