# Separate offline and online runs

`Player.x` normally makes offline material (triples, squares, bits, input masks) and uses it in the same run. It can also do the two apart:

| Option | What runs |
|---|---|
| `-mode all` (default) | makes material and uses it, as before |
| `-mode offline` | only makes material and stores it as one batch |
| `-mode online -batch <id>` | only uses that batch. No thread that makes material is started |

All players use the same mode, amounts, batch and, online, the same compiled program. In the offline and online modes they compare these first and stop with a message if something differs. A player started with `-mode all` by mistake does not take part in that comparison: the others stop with an error or after 5 minutes, and that player must be stopped by hand.

## Example
Build with every test switch of `src/config.h` at 0, otherwise both modes refuse to start:
```bash
docker build --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dreturn_triple_zero=0 -Dreturn_dabit_zero=0 -Dignore_share_db_count=0 -Dignore_dabit_db_count=0 -Dignore_triple_db_count=0 -Dreuse_circuit_zero=0" -t fanng-mpc:strict .
```
In a container of that image, with a test set loaded (`-e FANNG_SET=1`):
```bash
./compile.sh Programs/test_sfix
Scripts/offline-online.sh 20000,3000,60000 1000 Programs/test_sfix
```
The script starts every player twice, first offline, then online. By hand, player 0 runs:
```bash
./Player.x -mode offline -max 20000,3000,60000 -maxI 1000 0 Programs/test_sfix
./Player.x -mode online -batch <id printed by the offline run> 0 Programs/test_sfix
```

## How much is made
All amounts are **per online thread**. What `sbit` and `sregint` need depends on the set:
- **Sets without OT** have the file `Data/SharingData2.txt`: Replicated and most Shamir sets.
- **Sets with OT** do not have it: full threshold, Q2, and Shamir with many players (set 25, for example).

| Option | Material | Used for | Sets |
|---|---|---|---|
| `-max t,s,b` | triples, squares, random bits | `sint`, `sfix` | all |
| `-maxI n` | input masks, per player | private input, output to one player | all |
| `-dabits n` | daBits | changes between `sint` and `sbit` or `sregint` | all with a prime of at least 64 bits |
| `-mod2 n` | words of 64 mod-2 triples | `sbit`, `sregint`, circuits | without OT |
| `-abits n` | shared random bits | random `sbit` and `sregint` | with OT |
| `-aands n` | AND triples | AND of two `sbit` (one each) or `sregint` (64 each) | with OT |
| `-circuits number:n,number:n` | garbled circuits | `sregint` arithmetic, conversions, the `GC` instruction | with OT |

The numbers of the circuits:

| Number | Circuit |
|---|---|
| 0, 1, 2, 3, 4, 5, 6 | `sregint` add, subtract, multiply to 128 bits, multiply, divide, negate, compare with zero |
| 7 | `sint` to `sregint` |
| 100 to 105, 120 to 129, 66001, 66002 | the circuits that programs call by number (`src/GC/Base_Circuits.cpp`). 66001 is the comparison in the ReLU of `relu_lib` |

A stored garbled circuit is large, so this is practical for small networks only: with two players, circuit 66001 takes about 480 KB per player. The largest circuits do not fit in one MySQL packet when there are many players; the offline run then refuses to start. Raise `max_allowed_packet` (up to 64 MB) or store in files.

0 means none. The program is read only for its number of threads. Material is made in large steps, so a batch often holds more than asked for. Each run prints what is in the batch at the end.

An online run that runs out stops with an error and the batch is lost, so ask for enough.

## Where it is stored
Where `Data/StorageConfig-P<i>.txt` says (see [storage-config-file.md](storage-config-file.md)):
- **MySQL:** rows of `authenticated_material`, and one row per batch in `material_batch`. A database made before this feature needs `database/upgrade-material.sql` once. The server must have `innodb_flush_log_at_trx_commit=1` (the MySQL default): with another value a power cut can bring used items back, so both modes refuse to start.
- **Files:** a folder `Material-P<i>-<batch>` in the storage directory.

## What works online
`sint`, `sfix`, `sbit`, `sregint`, comparisons, conversions, circuits, ReLU, private input and output.

Refused with an error: the instructions that store or load single materials (`OTRIPLE`, `LOADTRIPLE`, `OSRAND`, `LOADSRAND`, `ODABIT`, `LOADDABIT`, `OGC`, `LOADGC`, `LOADCT`), so also programs that need matrix triples.

## Rules that keep it safe
- **Used once.** Items are taken in blocks. A block is erased in the storage before it is used. The rest of a block that a run does not need is lost.
- **A batch must end cleanly.** It can be used by several runs, one after the other. After a run that crashed, ran out or failed a check, it is refused for ever, because a failed check can reveal the MAC key.
- **On sets with MACs or OT, such a run also ends the keys.** These are the MAC keys (full threshold) and the choice bits in `Data/choicebits-P<i>` (all sets with OT), the key of the shared bits. A player cannot tell a crash from a failed check that reveals a key. While a run is going on, and after one that did not end cleanly, `Data/MaterialKey-<i>.in-use` exists, and both modes refuse to start with those keys. On sets with MACs, make new MAC keys for all players. On sets with OT, empty the files `Data/choicebits-P<i>` (the next offline run fills them); every batch made with the old ones is then refused too. So on these sets only one offline or online run can use the keys at a time. `-mode all` does not check this file: do not use it with those keys either.
- **Tied to the keys.** A batch works only with the MAC keys and, on sets with OT, the choice bits it was made with. The proof uses a secret in `Data/MaterialKey-<i>.key`, made by the first offline run. Keep that file with the MAC key, and out of the storage.
- **Never restore a copy** of a storage. The old items would come back and be used twice, which reveals private values. The program cannot detect this.
- Whoever can read a storage can read that player's shares. Protect it like `Data/`. **Stored garbled circuits also reveal that player's choice bits**, and these stay the same for later batches and for `-mode all`. If someone may have read or copied a storage with circuits, make new choice bits: deleting the batch is not enough. Erased data can remain on SSDs, in snapshots and in database logs.

## Deleting a batch
A refused batch still holds shares. The program does not delete it:
- **Files:** remove the folder `Material-P<i>-<batch>`.
- **MySQL:** both statements, with the id of the batch and the number of the player:
```sql
DELETE FROM authenticated_material WHERE BATCH = '<id>' AND PLAYER = <i>;
DELETE FROM material_batch WHERE BATCH = '<id>' AND PLAYER = <i>;
```

## Fake material for tests
If `Data/NetworkData.txt` asks for a fake offline phase, the material protects nothing. Both runs then need `-mock-material`.
