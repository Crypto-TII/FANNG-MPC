# Keys and Saved Values Between Runs

What `Data/` keeps from one run to the next, what you must delete, and how to start clean.

## In short
- Keep `Data/` of each player as it is between two runs that belong together. Do not copy, edit or restore single files.
- **New keys are for all players together.** When one player needs new keys, every player makes new ones.
- What was saved under old keys is useless with new ones. Delete it.
- After a run that failed, crashed, was killed or lost a connection, all players need new keys.

## What is kept
| File of player `i` | What it is | Who makes it |
|---|---|---|
| `Data/MKey-<i>.key` | The player's share of the MAC key. Secret | `Setup.x`, or `Scripts/install-mac-key.py` |
| `Data/MacBinding-<i>` | The encrypted MAC key shares of all players, with a hash. Only on full threshold sets | The first run with these keys |
| `Data/choicebits-P<i>` | The player's choice bits, and after them the seeds of the base OTs with the other players. Only on sets with OT (full threshold, Q2, Shamir with many players). Secret | The first run that finds the file empty |
| `Data/Memory-P<i>` | The player's shares of the memory. On full threshold sets its last line names the `MacBinding` it was made under. Secret | Every run; the next one reads it with `-memory old` |
| `Data/MaterialKey-<i>.key`, `.in-use`, `.burned` | Which keys may still be used, see [offline-online.md](offline-online.md#rules-that-keep-it-safe) | `Player.x` |
| Batches, garbled circuits, daBits, shares in MySQL | Stored material | `-mode offline`, `OGC`, `ODABIT`, `OTRIPLE`, `OSRAND`, the converter |

A test set with no real offline phase (the last lines of `Data/NetworkData.txt`) writes no `MacBinding`.

## Why the encrypted keys are kept
On full threshold sets every secret has a MAC under a key that no player knows. All values that a run uses together need the same key. Before this fix, every run encrypted the players' key shares again. A cheating player could add 1 to its share between two runs. Values of the first run then had MACs under one key, and new random values under another. When the sum of both was opened, the MAC check failed, and the number that it opened was the secret of the first run.

The attack is described in [Off-Key: Inconsistent MAC Keys Compromise Privacy in SPDZ-Family MPC, ePrint 2026/2533](https://eprint.iacr.org/2026/2533). **We thank its authors Marcel Keller, Sela Navot and Nirvan Tyagi**, who also proposed the fix: keep the encrypted keys of the first run and use them in every later run.

Four cases were fixed:

| Case | Who was affected | Now |
|---|---|---|
| A player changes its MAC key share between two runs | Full threshold sets, when a run uses secrets of an earlier one: `-memory old`, stored shares, daBits or batches | The first run keeps the encrypted keys. Later runs use them. Memory files and batches name them |
| A player ends the proof of the encrypted MAC keys early | Full threshold sets, every run | The other players stop |
| A player changes its choice bits between two runs | Sets with OT, when a run loads garbled circuits or daBits of an earlier one (`LOADGC`, `LOADDABIT`) | The base OTs are kept with the choice bits. Each run makes new seeds from them and a random number of all players |
| The dealers' key is not the players' key | Full threshold sets, when a run loads bounded random values made under another key | The key is tested first, on uniform random values stored for that |

A run that started with empty memory and loaded nothing stored was affected only by the second case.

## What to do when you upgrade
1. On sets with MACs or OT, delete what an older version stored: `Data/Memory-P<i>` (only with MACs), batches, garbled circuits, daBits, and shares in the table `share` that were made with `OTRIPLE` or `OSRAND`.
2. If a run ever failed with these keys, or you are not sure, make new keys (below).
3. Start the first run with `-memory empty` on all players. It replaces the old choice bits and writes `Data/MacBinding-<i>`.

Nothing can be done for values that were opened before.

## New keys
Every player runs this on its own machine, here player 0:
```bash
python2 Scripts/install-mac-key.py 0 --new
```
It makes a new random key share, deletes `Data/MacBinding-0` and empties `Data/choicebits-P0`. With a key from dealers, use `--replace`, see [offline-online.md](offline-online.md#new-keys-after-a-failed-run). Then delete what was saved under the old keys, and start with `-memory empty`.

Never write a number into `Data/MKey-<i>.key` by hand: the encrypted keys would stay the old ones, and every run would stop with `Mac Fail`.

## Messages
| Message | What to do |
|---|---|
| `player 1 has other settings: 'encrypted MAC keys ...'` or `'base OTs ...'` | The players' files are not from the same first run. New keys for all players |
| `Data/MacBinding-0 is missing, but the choice bits were used with one` | The same |
| `Data/MacBinding-0 is damaged, or was made with another Data/SharingData.txt or FHE key` | The same |
| `Data/Memory-P0 was made under other MAC keys, or by a version that did not keep them` | Start with `-memory empty`. The values in the file are lost |
| `player 1 ended the proof of the encrypted MAC keys early` | Player 1 does not follow the protocol, or runs another version. New keys for all players |
| `a run with the MAC keys or choice bits in Data/ did not end cleanly` | New keys for all players |

## Cost
The first run with new keys does the proof and the base OTs. Later runs skip both. On test set 18, a whole run of a program that needs almost nothing took 320 seconds the first time (312 before this fix), and then 152 and 172 seconds (before this fix 355). This was on a busy server with 6 CPUs for both players; most of the rest is offline material that every run makes.

## How it is tested
`docker/run-case.sh C11` runs the demo of the paper in a small form of our own, and the other three cases, on test set 18. See [test-cases-and-converter.md](test-cases-and-converter.md).
