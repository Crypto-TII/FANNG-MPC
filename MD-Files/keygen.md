# Keys without a dealer: PlayerKeyGen.x

Full threshold sets (SPDZ, like test set 18) need FHE keys and MAC keys. `Setup.x` makes them in one program, which sees every secret key: it acts as a dealer. `PlayerKeyGen.x` makes them with MPC among the players, so each player only ever holds its own share. Use it when no single party may see all keys. It is experimental.

It follows the protocol of Rotaru, Smart, Tanguy, Vercauteren and Wood, *Actively Secure Setup for SPDZ* (2019). It makes its own triples with MASCOT (oblivious transfer), in the two fields of the FHE moduli.

## Build
```bash
make keygen
```
It is not part of the default build: it compiles its own copy of the library in `KeyGen/lib`, because its fields are about three times longer than the prime and need a larger `gfp` (`KEYGEN_GFP` in `KeyGen/Makefile`). With 5 cores this took 1 minute 40 seconds. The program is `./PlayerKeyGen.x`.

## Run
Each player needs the same `Data/NetworkData.txt` and the certificates, as for `Player.x`. Then every player runs, at the same time:
```bash
./PlayerKeyGen.x <player> <bits of the prime> [threads]
./PlayerKeyGen.x <player> <bits of the prime> [threads in field 1] [threads in field 2]
```
The threads make triples, by default one in each field. It writes, in `Data/`:

| File | Content |
|---|---|
| `SharingData.txt` | full threshold, the prime, and the number of MACs: for short primes more than one, so that they have more than 80 bits together |
| `FHE-Key-<player>.key` | the public key and this player's share of the secret key |
| `MKey-<player>.key` | this player's share of each MAC key, chosen by the player alone |

It overwrites these files, deletes `MacBinding-<player>` and empties `choicebits-P<player>`, which belong to the old keys. What was stored under the old keys is refused, see [keys-between-runs.md](keys-between-runs.md). Only the owner of the key files can read them (mode 0600). For a prime of more than 64 bits, `Player.x` also needs the conversion circuit for that prime: run `./Setup.x 3`. The 128-bit prime that `PlayerKeyGen.x` picks is the one of test set 18, so set 18's circuit fits.

Example with two players on one machine, with the test certificates (never use them with real data):
```bash
cp Auto-Test-Data/18/NetworkData.txt Data/ && cp -R Auto-Test-Data/Cert-Store/* Cert-Store/
./PlayerKeyGen.x 0 16 & ./PlayerKeyGen.x 1 16
```

## Time
Two players on one busy x86-64 server in Docker, one thread per field:

| Bits of the prime | Prime | FHE ring | Memory per player | Time |
|---|---|---|---|---|
| 16 (smallest) | 65537 | N = 16384 | 3.7 GB | 29 minutes (6 cores) |
| 128 | the prime of set 18 | N = 32768 | 11.6 GB | 2 hours 45 minutes (8 cores) |

## Limits
- Prime sizes from 16 to 128 bits. Below 16 the program stops with a GMP error. Above 128 bits, `KEYGEN_GFP` and `MAX_MOD` (`CONFIG.mine`) must grow.
- Tested with two players, and with three players for a 16-bit prime (57 minutes with 4 cores).
- A player that detects cheating stops with `Some value is wrong somewhere`, or with `Hash Fail` when the players did not all get the same broadcast values. The others may then wait for ever and must be stopped by hand.
- The new bits for the secret key are checked across the two fields with random coefficients of 40 bits (`sec` in `KeyGen/KeyGenM.cpp`). The sum that this check opens is hidden by a random number that is 40 bits longer, made of extra bits that are thrown away.

## Tests
`Scripts/test-keygen.sh` makes keys for a 128-bit prime with two players and runs `test_array` and `test_sfix` on test set 18 with them. It replaces the keys in `Data/`, so use a fresh container with `FANNG_SET=18`, and a runtime with every test switch off. `BITS=16 Scripts/test-keygen.sh` makes keys for the smallest prime and checks the number of MAC keys.

`Scripts/test-keygen-faults.sh` lets player 0 cheat and checks that player 1 stops. Build with `EXTRA_FLAGS=-DFANNG_FAULT_INJECTION make keygen`; the runs use a temporary folder, so `Data/` keeps its keys.

| Fault | What player 0 does |
|---|---|
| `ot_inconsistent_rows` | uses other choice bits in half of the rows of an oblivious transfer |
| `mascot_wrong_c` | adds 1 to its share of a new triple |
| `keygen_known_challenge` | opens two wrong shares whose errors would cancel in a check with known coefficients |
| `keygen_two_seeds` | agrees on one seed with the last player and on another one with the others (three players or more) |

The first two take 20 seconds together. `keygen_known_challenge` stops only at the final check, after about 28 minutes, so name it: `Scripts/test-keygen-faults.sh keygen_known_challenge`. `keygen_two_seeds` stops at once, but needs the network data of three players (test set 19): name it too.
