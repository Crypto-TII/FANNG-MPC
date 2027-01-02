# Separate offline and online runs

How it works inside: [offline-online-design.md](offline-online-design.md).

**`-mode offline` and `-mode online` are experimental. Do not rely on them to protect real data.** On sets with OT, garbled circuits are opened before the inputs are known, and all of them share one key (`Delta`). We have no written security argument for that yet, see [the open questions](offline-online-design.md#7-questions-for-the-reviewer).

`Player.x` normally makes offline material (triples, squares, bits, input masks) and uses it in the same run. It can also do the two apart:

| Option | What runs |
|---|---|
| `-mode all` (default) | makes material and uses it |
| `-mode offline` | only makes material and stores it as one batch |
| `-mode online -batch <id>` | only uses that batch. No thread that makes material is started |

All players use the same mode, amounts, batch and, online, the same compiled program and option `-memory`. In the offline and online modes they compare these first and stop with a message if something differs. `-mode all` does that only on sets with MACs or OT, for the mode, the threads, the compiled program and the option `-memory`. On other sets, when a player is started with `-mode all` by mistake, the others stop with an error or after 5 minutes, and that player must be stopped by hand.

## Example
Build with every test switch of `src/config.h` at 0 and without `-DDETERMINISTIC`, otherwise both modes refuse to start:
```bash
docker build --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dreturn_triple_zero=0 -Dreturn_dabit_zero=0 -Dignore_share_db_count=0 -Dignore_dabit_db_count=0 -Dignore_triple_db_count=0 -Dreuse_circuit_zero=0 -Dreturn_dpf_zero=0" -t fanng-mpc:strict .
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
| `-dpfs bits:n,bits:n` | DPF items of 1 to 10 bits | secret indexes and comparisons with [DPFs](dpf.md) | two players with full threshold |
| `-dpf-masks n` | DPF masks | the same: one for each opening | two players with full threshold |
| `-shuffles n:n,n:n` | secret orders, as elements:how many | `Shuffle(n, 'stored')` of the [permutation library](permutation-lib.md#shuffles-made-in-the-offline-run) | all |

The numbers of the circuits:

| Number | Circuit |
|---|---|
| 0, 1, 2, 3, 4, 5, 6 | `sregint` add, subtract, multiply to 128 bits, multiply, divide, negate, compare with zero |
| 7 | `sint` to `sregint` |
| 100 to 105, 120 to 129, 66001, 66002 | the circuits that programs call by number (`src/GC/Base_Circuits.cpp`). 66001 is the comparison in the ReLU of `relu_lib` |

A stored garbled circuit is large, so this is practical for small networks only: with two players, circuit 66001 takes about 480 KB per player. The largest circuits do not fit in one MySQL packet when there are many players; the offline run then refuses to start. Raise `max_allowed_packet` (up to 64 MB) or store in files.

0 means none. The program is read only for its number of threads. Material is made in large steps, so a batch often holds more than asked for. Each run prints what is in the batch at the end.

An online run that runs out stops with an error and the batch is lost. On sets with MACs or OT the keys are lost too (see below), so ask for enough.

### How to find the amounts
Run the program once in the normal mode or online, with the build above (every test switch at 0). At the end, each player prints what every thread used and the options that an offline run needs for the same program:
```
Offline run for this program: -mode offline -max 11699,1,36114 -maxI 0
```
The options hold the largest amount that any thread used. A program whose loops depend on opened values can need more in another run. Matrix triples are listed too, but they come from the converter. A test build does not print the options: it does not count everything.

## Mock material, for tests only
`Test/Mock-Material.x` makes a batch for all players in one process, without a network and without an offline phase. It knows all keys and values, so its material protects nothing. `Data/` must hold the keys of all players:
```bash
make -C Test Mock-Material.x
./Test/Mock-Material.x -max 24000,100,37000
./Player.x -mode online -batch <id> -mock-material 0 Programs/test_sfix
```
It takes the options of an offline run, and `-threads n`. It can make DPF items of up to 20 bits. The batch is marked as mock: without `-mock-material` the players refuse it. `-corrupt <type>` makes one wrong share per block, to test the checks. `Scripts/test-mock-material.sh` runs programs on good and wrong material.

## Where it is stored
Where `Data/StorageConfig-P<i>.txt` says (see [storage-config-file.md](storage-config-file.md)):
- **MySQL:** rows of `authenticated_material`, and one row per batch in `material_batch`. A database made before this feature needs `database/upgrade-material.sql` once. The server must have `innodb_flush_log_at_trx_commit=1` (the MySQL default): with another value a power cut can bring used items back, so both modes refuse to start.
- **Files:** a folder `Material-P<i>-<batch>` in the storage directory. Use a directory outside `Data/`, where the keys are; only the test sets store in `Data`.

| Material | MySQL | Files |
|---|---|---|
| triples (101), squares (102), bits (103), input masks (104), mod-2 triples (105), daBits (106), shared random bits (107), AND triples (108), garbled circuits (109), DPF items (111), DPF masks (112), shuffles (113) | `authenticated_material`, the number is in `MATERIAL_TYPE` | one file per block: `<number>-<part>-<thread>-<block>-<items>` |
| state of a batch | `material_batch` | `batch` and `state` |
| matrix triples | `share` | not possible: `LOADCT` needs MySQL |

## What works online
`sint`, `sfix`, `sbit`, `sregint`, comparisons, conversions, circuits (`GC`, or `LOADGC` and `EGC`), ReLU, [DPFs](dpf.md), [shuffles](permutation-lib.md), private input and output.

Refused with an error: the instructions that store or load single materials (`OTRIPLE`, `LOADTRIPLE`, `OSRAND`, `LOADSRAND`, `ODABIT`, `LOADDABIT`, `OGC`).

**Matrix triples** (`LOADCT`) work too. They do not come from the batch but from the converter, see below.

## Matrix triples from the converter
Convolutions use matrix triples, which dealers make and the [converter](test-cases-and-converter.md) turns into shares for two players. An online run reads them from the `share` table of the player's MySQL database. All other material comes from a batch that was made **under the same MAC key**. So the order is:

1. Load each player's triples into the `share` table.
2. Each player installs its share of the dealers' MAC key, which the converter stores in `mac_key_share` of its `batch` table. The script reads it from standard input and never prints it:
```bash
python2 Scripts/install-mac-key.py <player> < share.txt
```
   It refuses to replace another key unless you add `--replace`, which also empties `Data/choicebits-P<i>`, on sets that have it. It installs one key, so it refuses sets with more than one MAC key (for example test set 21) and sets without MACs. Batches made under the old key are then useless.
3. Make a batch with `-mode offline`.
4. Run the program with `-mode online`.

What to know:
- Used triples are deleted, and the deletion is on disk, before the program uses them. This needs the `share` table in InnoDB (`database/upgrade-material.sql` changes an old database) and `innodb_flush_log_at_trx_commit=1`; otherwise the run refuses to load them.
- All players must have the same number of triples left. After a run that stopped half way, empty the table and load new triples.
- Triples under another key stop the run (`... shares made with another MAC key ...`), and then the batch and the keys cannot be used again.
- New MAC keys make the triples that are left useless: delete them.
- After a failed run the dealers must choose a new MAC key. New shares of the same key are not enough, and the players cannot see the difference.

`docker/run-case.sh C9` does all of this with test dealers.

## Rules that keep it safe
- **Used once.** Items are taken in blocks. A block is erased in the storage before it is used. The rest of a block that a run does not need is lost.
- **A batch must end cleanly.** It can be used by several runs, one after the other. After a run that crashed, ran out or failed a check, it is refused for ever, because a failed check can reveal the MAC key.
- **On sets with MACs or OT, such a run also ends the keys.** These are the MAC keys (full threshold) and the choice bits in `Data/choicebits-P<i>` (all sets with OT), the key of the shared bits. A player cannot tell a crash from a failed check that reveals a key. While a run is going on, and after one that did not end cleanly, `Data/MaterialKey-<i>.in-use` exists, and no run starts with those keys. The next run with new keys adds a tag of the old ones to `Data/MaterialKey-<i>.burned`, so they are refused for ever, also when they are put back later. With real keys, do not delete either file: without them the old keys are accepted again. For tests, see [below](#a-clean-new-run-with-the-same-test-keys). Make [new keys](#new-keys-after-a-failed-run); every batch made with the old ones is then refused too. On these sets a second run of the same player stops at once while one is going on (it holds `Data/MaterialKey-<i>.lock`). `-mode all` follows the same rules.
- **Tied to the keys.** A batch works only with the MAC keys, their encryption in `Data/MacBinding-<i>` and, on sets with OT, the choice bits it was made with. The proof uses a secret in `Data/MaterialKey-<i>.key`, made by the first run that needs it. The same secret encrypts the blocks: without it a batch cannot be read, and whoever has it can read every copy of the storage. Keep that file with the MAC key, and out of the storage and its backups.
- **One storage per player. Never copy or restore it.** Whoever reads the shares of all players can compute the secrets; only tests keep them in one database. After a restore the old items come back and are used twice, which reveals private values. The program cannot detect this.
- **Batches are encrypted.** Who reads only the storage, an old backup of it or a database log sees how much material there is, not what it is. Who also has `Data/MaterialKey-<i>.key` can read that player's shares, its choice bits if there are circuits, and the clear values of its own input masks. Together with what the player sent to the others, these give **its private inputs and private outputs, also of earlier runs**. If someone may have both:
  1. Delete the batches, and make [new keys](#new-keys-after-a-failed-run).
  2. Destroy every copy of the old MAC key and choice bits: after step 3 they are no longer refused.
  3. Delete the files `Data/MaterialKey-<i>.*`. The next run makes a new secret.
- **A changed or moved block stops the run** (`a stored block was changed, or moved from another place`), and the batch is lost. Who can write to a storage can still put back an old copy of it, see above.
- **Other stored material is not encrypted:** the matrix triples in the `share` table, and what `OTRIPLE`, `OSRAND`, `ODABIT` and `OGC` store. Protect that database like `Data/`. What `OGC` and `ODABIT` store also reveals the player's choice bits.
- **Erased data can remain** on SSDs, in snapshots and in database logs. `Player.x` warns when the binary log of the MySQL server is on, which is the MySQL default: it keeps every row that was erased, matrix triples in the clear. Switch it off with `skip-log-bin`.

## New keys after a failed run
On full threshold sets (18 to 21 of the test sets) a failed MAC check can show a cheater the MAC key. On all sets with OT (also 4, 5, 13 to 17 and 25) a failed run can tell a cheater something about the choice bits. It can look like a crash or a lost connection. So after a run that failed a check, crashed, was killed or lost a connection, `Player.x` refuses the old keys in every mode, also in the normal one:
```
Player 0 cannot start: a run with the MAC keys or choice bits in Data/ did not end cleanly. A failed check can reveal them. Make new ones: python2 Scripts/install-mac-key.py 0 --new, or --replace with a new share from the dealers (MD-Files/offline-online.md, "New keys after a failed run")
```
The other players stop too and say which player refused. Then **every** player makes new keys on its own machine, here player 0:
```bash
python2 Scripts/install-mac-key.py 0 --new
```
It writes a new random share of the MAC key to `Data/MKey-0.key`, without printing it (on sets with MACs), deletes `Data/MacBinding-0` (see [keys between runs](keys-between-runs.md)) and empties `Data/choicebits-P0`, which the next run fills. No other set-up is needed. When dealers made the MAC key, install a new share from them with `--replace` instead, see [above](#matrix-triples-from-the-converter).

- A player whose run ends with `End of prog` can go on with its keys only if the run ended so for all players. If not, this player needs new keys too: the next start says that the encrypted MAC keys or the base OTs differ.
- What was stored under the old keys cannot be used any more. Delete it: batches, stored triples and shares, garbled circuits, matrix triples from the converter (table `share`), files with shares (`output_shares`), and `Data/Memory-P<i>` (the option `-memory old` reads it). `Player.x` refuses old batches, an old memory file and old files with shares. A run that opens other old shares stops with `Mac Fail`, and then the new keys are lost too.
- The test scripts `test.sh`, `test-FullThreshold.sh`, `test_FS.sh` and `test_DB.sh` make new keys by themselves when an earlier test was stopped. `Scripts/run-online.sh` alone does not.
- Keys that an older version used need to be replaced once, on all players, see [what to do when you upgrade](keys-between-runs.md#what-to-do-when-you-upgrade).
- Sets with OT but no MACs (Q2, for example) have only choice bits. They are refused in the same way, and `--new` empties them.
- Someone without a certificate who takes the place of a player's connection stops the run, and that also ends the keys. Open the ports only to the other players.

### A clean new run with the same test keys
In tests the keys are not secret, so new ones are not needed. Delete the mark that a stopped or failed run left behind, the encrypted MAC keys, the note that there were any (`.bound`), and the choice bits, then start again. Do this for every player, and only while no run is going on:
```bash
rm -f Data/MaterialKey-*.in-use Data/MaterialKey-*.bound Data/MacBinding-* Data/choicebits-P*
```
- **Never do this with real data.** The failed run may have shown the MAC key to another player, and then wrong results can pass the MAC check. Make new keys instead, as above. With new keys you do not need to delete the files.
- A batch of the failed run stays refused. Make a new one.
- A new container starts without these files, unless its `Data/` is a folder of the host.

To check this on test set 18, which takes about 3 minutes:
```bash
docker run --rm -e FANNG_SET=18 fanng-mpc:testmode Scripts/test-mac-keys.sh
```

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
