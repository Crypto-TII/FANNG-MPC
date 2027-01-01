# Keys and Saved Values Between Runs

What `Data/` keeps from one run to the next, what you must delete, and how to start clean.

## In short
- Keep `Data/` of each player as it is between two runs that belong together. Do not copy, edit or restore single files.
- **New keys are for all players together.** When one player needs new keys, every player makes new ones.
- What was saved under old keys is useless with new ones. Delete it.
- After a run that failed, crashed, was killed or lost a connection, all players need new keys. This is a decision, not a side effect: a player cannot tell a crash from a check that failed and showed a part of a key. On sets without MACs and OT there are no such keys.

## What is kept
| File of player `i` | What it is | Who makes it |
|---|---|---|
| `Data/MKey-<i>.key` | The player's share of the MAC key. Secret | `Setup.x`, or `Scripts/install-mac-key.py` |
| `Data/MacBinding-<i>` | The encrypted MAC key shares of all players, with a hash. Only on full threshold sets | The first run with these keys |
| `Data/choicebits-P<i>` | The player's choice bits, and after them the seeds of the base OTs with the other players. Only on sets with OT (full threshold, Q2, Shamir with many players). Secret | The first run that finds no base OTs in the file |
| `Data/Memory-P<i>` | The player's shares of the memory. On full threshold sets its last line names the `MacBinding` it was made under. Secret | Every run; the next one reads it with `-memory old` |
| Files of `output_shares`, in `Data/` under the name given to the program | The player's shares. On full threshold sets a line `MAC-keys` in front of the first one names the `MacBinding` they were made under. Secret | A program with `output_shares`; `input_shares` reads them |
| `Data/MaterialKey-<i>.key`, `.in-use`, `.burned`, `.bound` | Which keys may still be used, and which MAC key shares had a `MacBinding`, see [offline-online.md](offline-online.md#rules-that-keep-it-safe) | `Player.x` |
| Batches, garbled circuits, daBits, shares in MySQL | Stored material | `-mode offline`, `OGC`, `ODABIT`, `OTRIPLE`, `OSRAND`, the converter |

A test set with no real offline phase (the last lines of `Data/NetworkData.txt`) writes no `MacBinding`.

## Why the encrypted keys are kept
On full threshold sets every secret has a MAC under a key that no player knows. All values that a run uses together need the same key. Before this fix, every run encrypted the players' key shares again. A cheating player could add 1 to its share between two runs. Values of the first run then had MACs under one key, and new random values under another. When the sum of both was opened, the MAC check failed, and the number that it opened was the secret of the first run.

The attack is described in [Off-Key: Inconsistent MAC Keys Compromise Privacy in SPDZ-Family MPC, ePrint 2026/2533](https://eprint.iacr.org/2026/2533). **We thank its authors Marcel Keller, Sela Navot and Nirvan Tyagi**, who also proposed the fix: keep the encrypted keys of the first run and use them in every later run.

Four cases were fixed:

| Case | Who was affected | Now |
|---|---|---|
| A player changes its MAC key share between two runs | Full threshold sets, when a run uses secrets of an earlier one: `-memory old`, stored shares, daBits or batches | The first run keeps the encrypted keys. Later runs use them. Memory files, batches and files with shares name them. A lost `MacBinding` is not made again for the same key |
| A player ends the proof of the encrypted MAC keys early | Full threshold sets, every run | The other players stop |
| A player changes its choice bits between two runs | Sets with OT, when a run loads garbled circuits or daBits of an earlier one (`LOADGC`, `LOADDABIT`) | The base OTs are kept with the choice bits. Each run makes new seeds from them and a random number of all players |
| The dealers' key is not the players' key | Full threshold sets, when a run loads bounded random values made under another key | The key is tested first, on uniform random values stored for that |

**Files with shares.** `input_shares` compares the line `MAC-keys` with the encrypted keys of this run before it accepts a share. Without the line, or with another one, the run stops before the shares are used. By then the run has started, so it also ends the keys. Only the file system (the default I/O) writes this line. The MySQL version and your own version through the I/O interface do not: with these, delete the stored shares yourself when the keys change.

A run that started with empty memory and loaded nothing stored was affected only by the second case.

## What to do when you upgrade
On sets with MACs or OT, every step is needed, and every player does all of them:
1. Delete what an older version stored: `Data/Memory-P<i>`, files written with `output_shares`, batches, garbled circuits, daBits, and the rows of the table `share`.
2. Make new keys (below). **All players, also when no run ever failed.** An older version left no note that a key share was already used, so `Player.x` cannot see it.
3. Start the first run with `-memory empty` on all players. It makes new choice bits and writes `Data/MacBinding-<i>`.

Nothing can be done for values that were opened before.

## New keys
Every player runs this on its own machine, here player 0:
```bash
python2 Scripts/install-mac-key.py 0 --new
```
It makes a new random key share, deletes `Data/MacBinding-0` and empties `Data/choicebits-P0`. With a key from dealers, use `--replace`, see [offline-online.md](offline-online.md#new-keys-after-a-failed-run). Then delete what was saved under the old keys, and start with `-memory empty`.

Never write a number into `Data/MKey-<i>.key` by hand: the encrypted keys would stay the old ones, the next run would stop with `Mac Fail`, and then all players need new keys.

## Messages
| Message | What to do |
|---|---|
| `player 1 has other settings: 'encrypted MAC keys ...'` or `'base OTs ...'` | The players' files are not from the same first run. New keys for all players |
| `Data/MacBinding-0 is missing, but the keys in Data/ were used with one` | The same |
| `Data/MacBinding-0 is damaged, or was made with another Data/SharingData.txt or FHE key` | The same |
| `Data/Memory-P0 was made under other MAC keys, or by a version that did not keep them` | Start with `-memory empty`. The values in the file are lost |
| `the shares on channel 1000 were stored under other MAC keys, or by a version that did not name them` | Delete the file, make new keys for all players, and store new shares |
| `OSRAND: the stored random values with bound 20 have no test values` | Delete these rows of the table `share`, make new keys for all players, and make new values |
| `player 1 ended the proof of the encrypted MAC keys early` | Player 1 does not follow the protocol, or runs another version. New keys for all players |
| `a run with the MAC keys or choice bits in Data/ did not end cleanly` | New keys for all players |

## Cost
The first run with new keys does the proof and the base OTs. Later runs skip both. On test set 18, a whole run of a program that needs almost nothing took 320 seconds the first time (312 before this fix), and then 152 and 172 seconds (before this fix 355). This was on a busy server with 6 CPUs for both players; most of the rest is offline material that every run makes.

## How it is tested
`docker/run-case.sh C11` runs the demo of the paper in a small form of our own, the same attack on a file with shares, and the other cases, on test set 18; in part also with three players (19) and several MAC keys (20). See [test-cases-and-converter.md](test-cases-and-converter.md).
