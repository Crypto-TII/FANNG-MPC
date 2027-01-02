# Changelog

FANNG-MPC runs programs, neural networks above all, on data that stays secret. Several computers, called *players*, each hold a random-looking piece of every value and compute on the pieces together. No player sees the data of another one. This technique is called secure multi-party computation (MPC). FANNG-MPC is based on [SCALE-MAMBA](https://github.com/KULeuven-COSIC/SCALE-MAMBA). It is **experimental research code**: use it to try ideas and to measure speed, not to protect real data.

This page says what changed in each version, why it matters, and what you must do when you upgrade. You do not need to know the code to read it.

## Versions at a glance

| Version | Date | What it is about | Should I upgrade? |
|---|---|---|---|
| [0.5.0](#050---to-be-released) | not released yet | New features: secret table lookups (DPFs), LeNet on your own picture, keys without a dealer, faster shuffles, guides | For the new features |
| [0.4.0](#040---to-be-released) | not released yet | **Security:** closes the Off-Key attack and other leaks. First library for secret shuffles | **Yes, everyone.** All players need new keys |
| [0.3.0](#030---to-be-released) | not released yet | Docker image, demos, offline and online runs apart, much less memory, fixed and faster assembler | Yes: it also fixes wrong results |
| [0.2.1](#021---to-be-released) | not released yet | **Security and bug fixes** only | **Yes, everyone** on 0.1.0 or 0.2.0 |
| [0.2.0](#020---2024-05-31) | 31 May 2024 | First open release | |
| [0.1.0](#010---2023-05-11) | 11 May 2023 | Start of the project | |

All players always need the same version. From 0.1.0 or 0.2.0, follow [one list of steps](#from-010-or-020-straight-to-the-newest-version). From a later version, go through the steps of every version between yours and the new one, oldest first.

## From 0.1.0 or 0.2.0 straight to the newest version

You do not need to install the versions in between. Take these steps once, in this order. They replace the lists *What you must do* of each version, which are for upgrades by one version.

1. **Check first, change nothing.**
   - The processor needs AES-NI, PCLMUL, SSE4.1, AVX and BMI2.
   - Your own certificates need RSA keys of 2048 bits or more and no SHA-1 signatures. The test certificates are fine.
   - Is your prime long enough? Comparisons and truncations need one bit more than before, and `dijkstra_optimized` needs 107 bits. If a program only just fitted, plan a longer prime.
2. **Stop all runs, on all players, and save** `CONFIG.mine`, `Data/`, `Cert-Store/` and every change you made in our files. The copy holds secret keys: protect it.
3. **Delete what the old version stored,** on all players: `Data/Memory-P<i>`, files written by `output_shares`, garbled circuits, daBits and the rows of the table `share`. Ask dealers or the converter for new matrix triples.
4. **Get the new version and install it once.** With Docker, build the image and copy your `Data/` and `Cert-Store/` to its volumes ([command](MD-Files/security-settings.md#the-files-of-an-older-version)). Without Docker, run `installation/setup-project.sh`. It overwrites `CONFIG.mine`, `Data/` and `Cert-Store/` with defaults, test keys and test certificates, so afterwards put your `Data/` and `Cert-Store/` back. Keep the new `CONFIG.mine` and copy only your own settings into it. Remove the lines for MPIR, Crypto++ and OpenSSL that the old guide told you to add to `~/.bashrc`, and load `installation/export-variables.txt` instead. **With or without Docker:** the saved copy still holds the files of step 3, so delete them again in the new `Data/`.
5. **Update the database, if you use one:** step 3 left nothing in its tables for stored material, so drop them and make new ones, in each database of each player:
   ```bash
   mysql <database> -e 'DROP TABLE IF EXISTS share, authenticated_material, garbled_circuit'
   mysql <database> < database/schema-io.sql
   mysql <database> < database/schema-gc.sql
   ```
6. **Set your build again.** `src/config.h` is a new file with **all eight test switches at 1**. If you had set them to 0, your new build is a test build that protects nothing until you set all eight to 0 again ([how](MD-Files/security-settings.md#the-strict-image)). Also put back your own input and output class in `src/Player.cpp` and your own triple types. Triple types need numbers from 777790.
7. **Change your programs** where they use one of these:
   - `a[0] = sint(3)` on an array or matrix of `sfix` now stores 3.0. Before, it stored 3 / 2^20.
   - `sfix.Matrix(rows, columns, x)`: the third argument is now the memory address. Remove it if you meant something else.
   - Opening more than 600,000 values at once now stops with an error. Open them in parts.
   - `dijkstra_optimized` returns a list of `sint`, and the call must be in the main thread.
   - `-min` and `-max` need three values each, for example `-max 10,10,10`.
   - The test commands `test_32.sh`, `test-n-10.sh` and `run_unit_tests.sh` are now `Scripts/test.sh 32`, `n-10` and `unit`.
8. **Make new keys.** With a longer prime, run `Setup.x` again first. In set-ups with MACs or OT, every player `i` then runs `python2 Scripts/install-mac-key.py <i> --new`, or `--replace` with new shares from the dealers. Do it also if no run ever failed. Then run `chmod 600 Data/*.key`.
9. **Build and compile everything again.** Without Docker, run `make clean` first. Programs compiled by an older version can give wrong results or not run.
10. **Start the first run with `-memory empty`, on all players.** When it works, destroy the saved copy of the old keys.

For the PyTorch notebooks, use Python 3.10 or 3.11 and a new environment.

## How to read this page

Each version has the same parts: *In short*, *What you must do* (the upgrade steps), *Security*, *Added*, *Changed*, *Removed* and *Fixed*. Parts with nothing in them are left out. A number such as #93 is the [issue on GitHub](https://github.com/Crypto-TII/FANNG-MPC/issues) with the background.

**Version numbers** follow [Semantic Versioning](https://semver.org/), and the form of this page follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/):

- **patch** (0.2.x): fixes only. If a fix affects your programs or stored data, the upgrade steps say so.
- **minor** (0.x.0): new features. Before 1.0.0 it may also change behaviour.
- **major**: from 1.0.0 on, changes that break programs or stored data.

Every release has a tag in git and the same text as [release notes on GitHub](https://github.com/Crypto-TII/FANNG-MPC/releases).

**Words used here**

| Word | Meaning |
|---|---|
| Share | One player's piece of a secret value. One share alone says nothing about the value |
| To open a value | The players put their shares together, and the value becomes public to them |
| MAC, MAC key | A tag on every share that shows if a player changed it. Nobody knows the whole MAC key. If a player learns it, that player can cheat unnoticed |
| Full threshold | A set-up that is safe as long as one player is honest. It uses MACs |
| Shamir, Q2 | Set-ups that need more honest players, for example two out of three |
| Test set | One of the ready-made set-ups in `Auto-Test-Data/`, with a number. Set 1 has three players with Shamir, set 18 two players with full threshold |
| Prime | All numbers are computed modulo a prime. Its size in bits limits how large they can be |
| Offline phase, material | Work that can be done before the inputs are known. It makes *material*: random values such as triples, which the *online phase* uses up |
| Triple | Material for one multiplication. A *matrix triple* is for one whole matrix product |
| Garbled circuit | An encrypted circuit of logic gates. Used for comparisons and ReLU |
| daBit | A random bit, shared in two forms. It converts values between numbers and bits |
| OT, base OT, choice bits | Oblivious transfer, a building block for bits and garbled circuits. The base OTs start it. The choice bits are a player's long-term secret in it |
| FHE | Fully homomorphic encryption. Full threshold set-ups use it to make triples |
| Dealer | Somebody trusted who makes keys or material for the players |
| Converter | The [FANNG-MPC-Converter](https://github.com/Crypto-TII/FANNG-MPC-Converter), a separate tool that turns matrix triples of one set of players into triples for another |
| `sint`, `sfix`, `sregint`, `sbit` | Secret types of the programming language: number modulo the prime, fixed-point number, 64-bit integer, bit. `cint`, `cfix` and `regint` are the public ones |
| Mamba, `scasm` | The two steps of compiling: Mamba turns a program into assembler, `scasm` turns that into bytecode |
| `Player.x`, `Setup.x` | The program that each player runs, and the one that makes keys and settings |

## [0.5.0] - to be released

### In short

New features. Programs can read an array at a secret place without reading all of it with costly multiplications, one command runs a neural network on your own picture, the players can make their keys without a dealer, and there are four ways to shuffle secret data, one of which can be prepared in the offline phase. Two old libraries are replaced by maintained ones. There are guides for writing programs, for security settings and for solving problems.

### What you must do

1. **Upgrade all players together.** Players of this version cannot run with older ones, because the base OTs use another library.
2. **Without Docker, save your files first:** `CONFIG.mine`, `Data/` and `Cert-Store/`. `installation/setup-project.sh` overwrites them with defaults, test keys and test certificates. Run it, put your files back, load `installation/export-variables.txt` in a new shell, run `make clean` and build again. This installs GMP in place of MPIR.
3. **Protect your key files:** run `chmod 600 Data/*.key`. Files made by an older version can still be readable for other users of the machine (#101).
4. **For builds with `-mode offline` or `-mode online`, and for every build for real data:** add `-Dreturn_dpf_zero=0` to the build flags. It switches off a new test switch (#99).
5. **If you made your own matrix triple types with the numbers 777780 to 777789,** as the old guide showed: these numbers now belong to LeNet. Give yours numbers from 777790, in `src/Converter/Base_Triple.cpp`, in `Compiler/offline_triple_lib.py` and in the column `CHANNEL` of the table `share` (#100).
6. **If you call `sfix.Matrix(rows, columns, x)` with a third argument:** it is now used as the memory address. Remove it if you did not mean an address, for example `0`, and compile again (#105).

### Security

- **Key files can be read only by their owner.** `Setup.x` used the default file mode, so other users of the same machine could often read the secret keys. It now writes them with mode 0600, as `PlayerKeyGen.x` does (#101).
- **Enough MAC keys for short primes.** `PlayerKeyGen.x` always made one MAC key. That is too weak for primes of 80 bits or less: a cheating player has a better chance to guess it. It now makes as many as the prime needs. Make new keys if you used it for such a prime (#101).
- **Elliptic-curve code with constant time.** The base OTs now use the P-256 curve of OpenSSL. With Crypto++, the time of a multiplication could depend on the secret number, which somebody who measures it could use.

### Added

**Secret table lookups and comparisons with DPFs** (experimental, two players with full threshold, #99, guide `MD-Files/dpf.md`)

- A distributed point function (DPF) is a pair of short keys that marks one place in a table, while neither player can see which one. `Compiler/dpf_lib.py` uses it to read or write an array at a secret index, and to compare `sint` values or test them for equality.
- It is faster where it applies. Measured: 1000 comparisons take 282 ms instead of 678 ms, and 1000 equality tests 101 ms instead of 362 ms.
- The two players make the material themselves, with `-mode offline -dpfs` and `-dpf-masks`, for items up to 10 bits. `Mock-Material`, a dealer for tests, makes them up to 20 bits.
- Two new instructions of the virtual machine, `MASKDPF` and `EVALDPF`, and a test switch `return_dpf_zero` in `src/config.h`. Like the other test switches it is on by default; secret indexes are then opened, so switch it off for anything but tests.

**LeNet on your own picture, with one command** (#100, guide `MD-Files/lenet-demo.md`)

- LeNet is a small neural network that recognises handwritten digits. The demo runs the whole flow: three dealers make matrix triples with FANNG-MPC's own offline phase, the converter turns them into shares for two players, the players run the network on your picture, and plain Python checks the result.
- Everything in one container: `docker compose run --rm demo-lenet <picture>`. Each party in a container of its own: `docker/demo-lenet.sh <picture>`.

**Keys without a dealer** (experimental, full threshold, #101, guide `MD-Files/keygen.md`)

- `PlayerKeyGen.x`, a program of SCALE-MAMBA that no longer compiled, builds again with `make keygen`. With it, the players make their encryption and MAC keys together, so nobody ever sees them all.
- Its checks are now complete: the oblivious transfers, the triples and the values that players send to all others. A failed check stops the run with an error.
- It is slow: 1.5 to 3 hours with a 128-bit prime. It was tested with two and three players.

**More ways to shuffle secret data** (#103, guide `MD-Files/permutation-lib.md`)

- `Shuffle(n, method='auto')` picks the cheapest method that is safe in your set-up, and the compiler prints which one. You can also name one. Version 0.4.0 has only the first:

  | Method | How it works | Where it runs |
  |---|---|---|
  | `sort` | Sorts by secret random numbers | Every set-up, but it needs a long prime |
  | `waksman` | Each of some players secretly sets the switches of a network | Every set-up, short primes too |
  | `reshare` | Pairs of players reorder and share the values again | Shamir with three players, of which one may cheat, and a prime of more than 80 bits |
  | `matrix` | Each of some players secretly gives a permutation matrix, and the data is multiplied with it | Every set-up, up to 512 rows |

- For 128 elements and two players who set switches, `waksman` takes 4 rounds and about 1/100 of the material of `sort`. `reshare` takes 13 rounds and about one multiplication per value. `matrix` moves data in very few rounds, two with two such players, but needs far more triples. It is for few rows on a slow network, and `auto` does not pick it by itself.
- **Shuffles made beforehand** (experimental). `-mode offline -shuffles 128:10` makes and checks ten secret orders of 128 elements. In the online run, `Shuffle(128, 'stored')` takes one of them without any communication. Each is used once.
- **Shuffles with matrix triples of dealers.** With `dealers=True`, `matrix` takes its products from the table `share`, as the new triple types 777770 and 777771. This is for two players with full threshold and one MAC key. Nobody checks these triples, so the players must trust the dealers; that is why you have to ask for it.
- With each method, a player who cheats in the shuffle makes the run stop. Dealers are the exception named above.
- New functions: `sort_by_key` sorts rows by a secret key and keeps rows with equal keys in their old order. `rotate` moves data round by a secret number of places.
- `Programs/bench_shuffle` measures what each method costs on your machines. The guide also compares the methods with those of MP-SPDZ, another MPC system, which is 2 to 12 times faster.

**Guides** (#81)

- How to write programs, with ten example programs: `MD-Files/mamba-language-guide.md`. `Scripts/test.sh guide` runs them and compares the output with the page (#82).
- What to set before real use, with a table of all test sets: `MD-Files/security-settings.md`. How to report a weakness: `SECURITY.md` (#83).
- Troubleshooting, `MD-Files/troubleshooting.md`, and an index of all guides at the top of the README. The architecture page now shows the offline and online runs (#84).
- How to run and measure a program, with the options of `Player.x` and what makes a timing wrong: `MD-Files/running-and-measuring.md`.
- The README starts with what FANNG-MPC is, that it is experimental, and one command that shows it working. Its old list of features moved to the guides.
- One list of steps to go from 0.1.0 or 0.2.0 straight to the newest version, at the top of this page.
- Running on several machines: open the ports of the containers on one address only, and a complete first run (`MD-Files/security-settings.md`).
- The page on test cases and the converter is now two pages: `MD-Files/test-cases.md` and `MD-Files/converter.md`. The design and the measurements of the shuffles have a page of their own, `MD-Files/permutation-lib-design.md`.

### Changed

- **GMP 6.3.0 replaces MPIR 3.0.0** for large numbers. MPIR is no longer maintained. `yasm` is no longer needed. Your programs and your stored material do not change.
- **OpenSSL replaces Crypto++,** which is no longer needed (see *Security*).
- **`Programs/matrix_triples_generation` makes real random triples.** Before, it made matrices of ones. It writes the triples for LeNet with one input channel to the channels 777780 to 777784, or 777785 to 777789 with `LENET=small` (#100).

### Fixed

- **FANNG-MPC runs on Macs with an Apple chip.** The players used to stop with `Hash Fail` or `Receiving error`. The image now needs one extra build option there, `-mno-bmi2`: `FANNG_EXTRA_FLAGS=-mno-bmi2 docker compose run --rm --build demo`. The guide is `MD-Files/macos-docker.md`. On x86-64 machines nothing changes (#9).
- **`sfix.Matrix` uses the address it is given.** `sfix.Matrix(rows, columns, address)` ignored the address without an error, so a program could read other values than it meant to (#105).
- **`Player.x` no longer waits for ever for an impossible amount.** It refuses a `-min` that the offline phase can never reach, for example more than 100,000 squares.
- **Plain `make` ends.** It called itself again and again when a documentation folder was missing, as in the Docker image.

## [0.4.0] - to be released

### In short

**A security release. Everyone should upgrade, and all players need new keys.** It closes an attack on secrets that are kept from one run to the next, and several other ways in which a cheating player, or in two cases any player, could learn a secret. It also brings the first library for secret shuffles.

The attack is described in [Off-Key: Inconsistent MAC Keys Compromise Privacy in SPDZ-Family MPC, ePrint 2026/2533](https://eprint.iacr.org/2026/2533). We thank its authors Marcel Keller, Sela Navot and Nirvan Tyagi for the report ([#93](https://github.com/Crypto-TII/FANNG-MPC/issues/93)).

**Am I affected?**

| You use | Problem in older versions | Who could learn something |
|---|---|---|
| Any set-up with security against cheating players | Opened values were checked too late | A cheating player |
| `dijkstra_optimized` of the graph library | The order of its steps showed something about the secret weights | Every player |
| A prime below 64 bits, and conversions between `sint` and bits | The conversion material was public | Every player |
| Full threshold, and secrets kept from an earlier run | The Off-Key attack | A cheating player |
| Full threshold, every run | The proof of the MAC keys could be cut short | A cheating player could get wrong keys accepted |
| A set-up with OT, and garbled circuits or daBits stored by an earlier run | The same idea as Off-Key, with choice bits | A cheating player |

### What you must do

1. **Upgrade all players together,** then build again and **compile every program again.** Some fixes are in the compiled program.
2. **Make new keys for all players** in set-ups with MACs or OT: `python2 Scripts/install-mac-key.py <i> --new` for each player `i`, or `--replace` with new shares from the dealers. Do this even if no run ever failed: `Player.x` cannot see that an older version used a key.
3. **Delete everything that an older version stored** in these set-ups: `Data/Memory-P<i>`, files written by `output_shares`, batches, garbled circuits, daBits and the rows of the table `share`. Delete stored daBits in set-ups with a prime below 64 bits too. Then start with `-memory empty`. [All steps](MD-Files/keys-between-runs.md#what-to-do-when-you-upgrade).
4. **Full threshold, files with shares:** a file that `input_shares` reads now needs a line that names its MAC keys. `output_shares` writes it. Files of an older version are refused.
5. **Full threshold, bounded random values stored by `OSRAND`:** those of an older version are refused. Delete them from the table `share` (the channel is the bound) and make new ones. `OSRAND` now also takes one fresh triple per MAC key and value.
6. **Databases for a prime below 64 bits:** load the procedure `InsertBatchData` of `database/schema-io.sql` again.
7. **Programs with `dijkstra_optimized`** now need a prime of 107 bits or more, and the call must be in the main thread.

### Security

**Every program**

- **Opened values are checked before they are used.** The players checked opened values only after about 100,000 of them and at the end of a thread. Until then, a player that had changed a value could read a secret from a later opening. This also concerned comparisons, conversions, and truncations, which every product of `sfix` numbers contains. Now each opening is checked before the program goes on with it ([details](MD-Files/revealing-values.md)).

**Secrets that are kept between runs, full threshold**

- **The Off-Key attack is closed.** Each run encrypted the MAC keys again. A player that changed its part of the key between two runs could make the MAC check fail in such a way that it showed a secret of the earlier run. This concerned `-memory old` and stored shares, triples, daBits and batches. Now the first run keeps the encrypted keys in `Data/MacBinding-<i>`, and every later run uses this copy (#94).
- **A lost copy is not made again.** If `Data/MacBinding-<i>` is missing, all players need new keys (#94).
- **Stored data names its keys.** Memory files, batches and files with shares say under which keys they were made. A run with other keys refuses them before it opens anything. Shares stored in MySQL by a program, or through your own storage code, have no such name: delete them yourself when the keys change (#95).
- **All players compare the encrypted keys,** also before an online run (#95). With three or more players they also check in the first run that everybody received the same ones (#93).
- **A failed check on loaded shares shows nothing about them.** When stored shares did not fit the key, for example because a dealer had used another one, the check opened a sum of the stored values. Now the key is tested first, on random values stored only for that (#93).

**Every run, full threshold**

- **The proof of the MAC keys cannot be cut short.** At the start, each player proves that its encrypted key is right. A player could stop after the first round, and the others accepted a proof with 16 bits of security instead of 128. Now the run stops (#93).

**Garbled circuits and bits**

- **Choice bits cannot be changed between runs.** In set-ups with OT, a player that changed its choice bits between two runs could read single shares, when a program added bits of both runs and opened the sum. Only its own check saw it. This concerned runs that load garbled circuits or daBits of an earlier run (`LOADGC`, `LOADDABIT`). Now the base OTs of the first run are kept with the choice bits, and each later run makes its seeds from them and a fresh random value of all players (#93).
- **Choice bits also end after a bad run.** With Q2, and Shamir with many players, a run that failed, was killed or lost a connection now also makes the choice bits useless, because such a run can reveal them (#95).
- **daBits for primes below 64 bits are secret again.** Making them also opened them, so every player could read each value that a program converted between `sint` and `sbit` or `sregint`. Now only the daBits that are used up for the check are opened.
- **The daBit check has the strength it claims.** Its parameters did not count that any group of daBits can be the bad one. In one case this gave a chance of 2^-37 to cheat, instead of the intended 2^-40. The parameters and the random order are corrected, and all checks end before a daBit is used.

**Graph library, every set-up**

- **`dijkstra_optimized` hides the order of its steps.** This function finds shortest paths in a graph with secret weights. All players saw in which order it visited the vertices, and that depends on the weights. The shuffle that should have hidden it was an empty placeholder. Now each call first puts the graph in a new secret order. Your program must still check that weights which a player enters are from 0 to 99999 ([why](MD-Files/mpc-graph-lib.md#limits)).

**Files**

- **Memory is saved safely.** It is written before a run counts as ended, and a crash cannot leave half a memory file (#95).

### Added

- **A library for secret shuffles,** `Compiler/permutation_lib.py`. It puts secret vectors and matrices in a random order that no player knows, and applies, reverses and combines secret permutations. It needs a long prime: 97 bits for 16 elements, 118 bits for 1024. Guide: `MD-Files/permutation-lib.md` (#98).

### Fixed

- **`dijkstra_optimized` gives the right distances.** It was wrong for most graphs: when two vertices changed places, their columns and results stayed behind. The result is now a list of `sint` only, and the weights that go in are not changed.
- **MySQL keeps all MACs.** In set-ups with several MAC keys, only the last MAC of each share was stored (#93).
- **Fast start with a prime below 64 bits.** Set-ups such as test set 20 spent many minutes at every start on the search for daBit parameters (#96).

## [0.3.0] - to be released

### In short

FANNG-MPC now runs from a Docker image, with a demo that needs one command. The slow preparation can run before the inputs are known, separately from the fast part. Players use far less memory: a small test needs 0.14 GB instead of 3.7 GB. Large programs compile in minutes instead of over half an hour. The assembler had faults that gave wrong results without an error; they are fixed, so compile your programs again.

### What you must do

1. **Upgrade all players together and compile every program again.**
2. **Without Docker, save your files first:** `CONFIG.mine`, `Data/` and `Cert-Store/`. `installation/setup-project.sh` installs OpenSSL 3.5 and overwrites them with defaults, test keys and test certificates. Run it again and put your files back.
3. **Check your certificates.** RSA keys below 2048 bits and SHA-1 signatures are refused. The test certificates are fine.
4. **Check your processor.** `Player.x` and `Setup.x` need an x86-64 CPU with AES-NI, PCLMUL, SSE4.1, AVX and BMI2, and stop at the start without them.
5. **Update an existing database once** with `database/upgrade-material.sql`.
6. **Make new keys once, in set-ups with MACs or OT, if you are not sure that every earlier run ended well.** Runs that failed before this version left no mark ([how](MD-Files/offline-online.md#new-keys-after-a-failed-run)).
7. **Give `-min` and `-max` three values each,** for example `-max 10,10,10`.
8. **Use the new test commands:** `test_32.sh`, `test-n-10.sh` and `run_unit_tests.sh` are now `Scripts/test.sh 32`, `Scripts/test.sh n-10` and `Scripts/test.sh unit`.
9. **For the PyTorch notebooks** (LeNet and Pruned ResNet), use Python 3.10 or 3.11 instead of 3.8, and run `pip install -r requirements.txt` in a new environment (#102). The datasets are no longer in the repository; a script downloads them.

### Security

- **Keys are not used again after a bad run.** A run that failed a check, crashed or was killed can reveal part of the MAC key or the choice bits. In set-ups with MACs or OT, `Player.x` now refuses to start with the old ones. `Scripts/install-mac-key.py <player> --new` makes new ones. A second run of the same player at the same time is refused, and players with different programs or `-memory` options stop before the keys are in use (#79).
- **46 security alerts of GitHub in third-party packages are closed,** by newer versions or by removing the package (#102).
- **No passwords in error messages.** Messages about the storage settings name the line and never print its text (#52).
- **No shares in debug output.** Debug code no longer writes sent and received shares (#52).
- **No run without good randomness.** If `/dev/urandom` is missing, the program stops (#52).

### Added

**Offline and online runs apart** (experimental, [#64](https://github.com/Crypto-TII/FANNG-MPC/issues/64), guide `MD-Files/offline-online.md`)

- **Two new modes.** `Player.x -mode offline` makes a batch of material and stores it. `-mode online` only uses stored material and never starts the slow offline part. Without the option, both run together as before (#68).
- **All material can be made in advance:** triples, squares, bits, input masks, triples for bits, shared bits, garbled circuits, and daBits for primes of at least 64 bits (#70 to #74).
- **Storage in MySQL or in files.** Every block is encrypted with a key that stays in the player's `Data/` folder. It is taken once and erased before it is used. A block that was changed or moved is refused, and `Player.x` warns if MySQL keeps a log that would hold a copy (#66, #67).
- **Rules against misuse.** The players compare their options before they use any material (#68). After a run that did not end well, the batch is refused (#68). Both modes refuse a build with test switches or with `-DDETERMINISTIC` (#69).
- **Help with the amounts.** Each run prints how much material it used, as options for the next offline run (#76).
- **Matrix triples of the converter** can be used online. `Scripts/install-mac-key.py` installs the MAC keys that belong to them. This works in set-ups with exactly one MAC key (#75).
- **`Mock-Material`,** a program for tests that writes material of every type, right or with one wrong share (#69).
- The modes are experimental, because one question about the security of garbled circuits made in advance is still open. The design page explains it and lists the size of the material (#65, #78).

**Docker and demos**

- **A Docker image** for x86-64 that builds everything with fixed versions of all tools. It is built in test mode and checks at the start that the processor is good enough (#7).
- **A first demo with one command:** `docker compose run --rm --build demo` builds the image, runs the tutorial with three players and checks every result. Without Docker: `Scripts/demo.sh` (#80).
- **A demo with the converter in one container:** test dealers and the converter make matrix triples, two players use them in a small network layer, and every value is checked. Build its images first (`MD-Files/converter.md`), then run `docker compose run --rm demo-converter` (#17).
- **Ready-made set-ups with Docker Compose:** MySQL 8.4 for the storage tests, and two players in two containers (#7, #8).
- **An image for the converter,** fixed to one release, built only when you ask for it (#18).
- **One install script** for Ubuntu 20.04 without Docker, with the same versions and checksums (#7).

**Tests**

- **Test cases C1 to C10, each with one command,** `docker/run-case.sh`. They cover single programs, the converter, two containers, the database, and offline and online runs (#19, #24, #77).
- **Automatic tests on GitHub:** a short set for every pull request, the long ones on `develop`, every week and on demand (#21, #77).

**Documentation**

- An architecture page with the design of the system, how a program is compiled and run, and the known limits (#7).
- Guides for macOS, `MD-Files/macos-docker.md`, and for the test cases and the converter (#9, #23).
- How the project is built, `architecture/software-factory/`: keywords, branches, versions and this changelog (#15).
- The README shows where to start and which pages are ours. The older pages match the code, and their examples use the real names (#23).

### Changed

**Speed and memory**

- **Memory grows with use.** `test_array` needs 0.14 GB per player instead of 3.7 GB (#50, #51).
- **The Mamba compiler takes about half the time** and gives the same assembler (#51).
- **`scasm` is much faster on large programs.** Its time now grows in proportion to the program. `test_sigmoid`, `test_folding_lib` and `test_float` took over 35 minutes each on a busy server, and now less than two (#25).
- **`compile.sh` rebuilds only what changed.** You no longer need `make clean` (#51).
- **Less waiting.** Players go on as soon as material arrives (#51), and waiting for a connection no longer keeps a processor core busy (#52).
- **The test database keeps no binary log.** One long test takes 6 minutes instead of over 3 hours (#26).

**Behaviour**

- **A warning in test mode.** `Player.x` says at the start when it was built with the test switches. Test mode stays the default (#48).
- **Test switches without editing code.** The switches in `src/config.h` can be set with `-D` in `EXTRA_FLAGS` (#7).
- **Tests fail when something is wrong.** The test scripts report an error when any player fails or a result is wrong, also for the database and file tests. `run_tests.sh` names the test sets that failed. `Scripts/test.sh unit` runs the unit tests that need no database, except two heavy ones (#48).
- **`make test` stops on compile errors** and rebuilds what changed (#51).
- **Your secrets stay out of Docker images:** local keys, certificates, passwords and triple files are not copied. A change in the docs no longer compiles everything again (#53).

**Newer packages**

- OpenSSL 3.5, supported until April 2030, replaces 1.1.1 (#7).
- PyTorch 2.13.0, torchvision 0.28.0, IPython 8.39.0 and Matplotlib 3.7.5 for the notebooks, and `regex` 1.5.6 for the assembler. `scasm` and `wasca` need fewer packages. Their log output (`RUST_LOG`) is now one plain line per message, and the help text has no colours. The unused `Assembler/Cargo.lock` is gone (#102).

### Removed

- Compiler modules that could not be imported: `oram`, `path_oram`, `circuit_oram`, `gs`, `dijkstra`, `machine`, `permutation`, `NotUsed` and `GC` (#49).
- C++ classes that nothing used, duplicate scripts, the old CMake build and the Rust runtime. The runtime is the C++ one (#7, #49).
- The datasets (#7).

### Fixed

**Wrong results from the assembler, without an error** (#27). Compile your programs again.

- **Two openings no longer mix.** An opening that used a value from before a `print` could start before another one had ended, and their values got mixed. If two openings overlap, `scasm` now stops with an error.
- **Old values in loops stay.** In a loop, `old.load_other(x)` followed by `x.load_other(x + 1)` gave the new `x` in `old`. A comparison before a jump had the same fault.
- **Sums add all their values.** `sums` and `sumc` could lose inputs that were written one by one, and a sum of one value or none gave a wrong result. A size beyond the end of the vector is now a compile error.
- **Memory keeps its order.** When two stores, or a load and a store, could use the same address, a later store could come first.
- **Loops clean up the stack.** Each `while` or `for` loop over registers left a value on the stack, which a later `pop` then got. The Mamba compiler with `-D` had the same fault.
- **Vectors stay whole.** Copying one element of a vector, or using a vector after a jump, could give a wrong result or an error. A conversion whose result was not used could remove the first instruction of the program.
- **Jumps read the right register.** `scasm` could move a result away from the register that a conditional jump read.
- **Matrix triples are loaded before they are used.** `scasm` could merge requests of different sizes, or move them before the load.

**Other faults of the compilers**

- `scasm -O0` works again; nearly every program stopped with `unimplemented instruction: nop` (#27).
- `invint` compiles (#27).
- With `-D`, the Mamba compiler keeps the code that writes registers which are used as one vector (#52).
- `relu` and `softmax` give an error for an unknown option, instead of no result (#52).
- A Python `for` over a `Matrix` ends after the last row; it compiled for ever (#52).
- `cargo test -p scasm` passes, and fails when the output of the assembler changes (#27).

**Matrix triples and the database**

- Matrix triples are loaded and deleted in one step, so two threads cannot get the same ones (#40, #75).
- `get_next_matrix_triple_as_matrix` works; programs that called it did not compile. It and `get_specific_matrix_triple_as_matrix` give the product the right number of rows (#41).
- `database/setup-mpclib-database.sh` makes all tables on your own MySQL server; it stopped before the tables for garbled circuits (#41).

**Running**

- Messages over 2 GB stop with an error; they were cut (#52).
- Addition for primes of up to 64 bits is right when the result overwrites an input (#51).
- `run-lenet.sh` and `run-pruned-resnet.sh` run with all players; the players without input stopped (#19).
- The `-DDEBUG` build compiles (#52).

## [0.2.1] - to be released

### In short

**Security and bug fixes only. Everyone on 0.1.0 or 0.2.0 should upgrade.** Some programs gave wrong results without an error, and a cheating player could pass or skip some checks.

### What you must do

1. **Upgrade all players together.** Players of this version cannot run with older ones (#55).
2. **Delete old material.** Each player empties its `Data/choicebits-P<i>` and deletes garbled circuits stored by an older version. They do not work with this version (#55).
3. **Compile every program again.** Programs that only just fitted their prime may now stop with `Tape requires prime of bit length ...`, because truncations, comparisons and equality tests need one bit more. Use a longer prime then (#37).
4. **Look for `a[0] = sint(3)` on `sfix` arrays and matrices.** It now stores 3.0, as one expects. Before, it stored the raw value, 3 / 2^20 (#37).
5. **Open at most 600,000 values at once.** More now stops with an error. Before, the results were wrong (#36).
6. **Give all players the same rows of stored shares, in the same order.** If not, the run stops (#40).

### Security

These affect 0.1.0 and 0.2.0 ([#54](https://github.com/Crypto-TII/FANNG-MPC/issues/54)).

- **Copied commitments are rejected.** The players make random numbers together: each first commits to its part, then shows it. A player could copy the commitment of another one and so force the result to a value it knew. A commitment now also belongs to one player (#56, #57).
- **Strong random seeds for the base OTs.** They came from a generator that was started only with the clock. They now come from the operating system (#56).
- **Seeds keep their full strength.** An internal function (CBC-MAC) used only 1 of every 16 bytes, which left about 32 secret bits in the seeds of the base OTs. It now uses all of them (#55).
- **Choice bits are independent.** A player's long-term choice bits and its first random bits came from the same random numbers (#55).
- **Two checks that did not check.** The check of bit triples with Q2 compared with the wrong value, and an opened bit that was neither 0 nor 1 passed the MAC check. Both now stop the run (#56).
- **One check more for daBits.** With large primes, a MAC check was missing after the daBit check (#56).
- **Data from other players is checked** for length, size and range before use, including the messages of proofs. Before, a wrong message could make a player read outside its memory (#57).
- **Broadcasts are compared with sender and length,** so a player cannot send different data to different players by moving the borders between messages (#57).
- **Connections need TLS 1.3.** Connections with a wrong or repeated player number, or that stay silent, are closed (#56, #57).
- **Clear advice after a failed MAC check:** the error says to make new MAC keys and to throw away the material made with the old ones (#57).

### Changed

- The installation scripts link Crypto++ correctly ([pull request 4](https://github.com/Crypto-TII/FANNG-MPC/pull/4)).
- There is more documentation for the nix shell ([pull request 6](https://github.com/Crypto-TII/FANNG-MPC/pull/6)).

### Fixed

**Results that were wrong without an error** ([#35](https://github.com/Crypto-TII/FANNG-MPC/issues/35))

- **Opening many values at once.** With 100,000 or more values from several vectors in one opening, only a part was opened (#36).
- **Fixed-point numbers and matrices.** A secret integer stored in an `sfix` is scaled once. Constants ask for a prime that is large enough. Matrix products are masked with their full size before they are rounded; the mask was too small before. Padding a matrix keeps its type (#37).
- **Division.** Dividing a vector of `sfix` or `cfix` by public numbers is right; single values were right before. `40 / t` with a secret integer `t` no longer computes `t / 40` (#86).
- **Instructions.** Shifts of field elements keep all bits. The equality test with Q2 is right. `RANDFLOAT` gives all players the same numbers, also with several threads. Matrix triples use their own instruction. A stored garbled circuit is the one that the program asked for; it was always the first one (#38).
- **Encryption (FHE).** Three small faults: adding plaintexts did not always reduce the result, a size check ignored negative numbers, and the search for parameters ignored one of its settings (#39).
- **Material for several threads.** Each thread takes its own part of stored shares, garbled circuits and daBits. Two threads could get the same ones, which can reveal inputs. The players also check that they hold the same number of rows (#40).

**Programs that did not compile or run** ([#11](https://github.com/Crypto-TII/FANNG-MPC/issues/11))

- `or_op`, `mul_op` and `xor_op` work again with `PreOpL`. This was broken in 0.2.0 and stopped 12 test programs (#12).
- Three unit tests compile again: `Test-Serialization`, `Test-GC_Storage` and `Test-Choicebits` (#13).
- Programs that compare single values and then vectors in the same block compile (#87).

**Crashes and lost output** ([#41](https://github.com/Crypto-TII/FANNG-MPC/issues/41))

- **Files and database.** A missing file or a channel that was not opened gives an error, not a crash. Output is complete, also when the program did not close the channel (#42).
- **Stored garbled circuits.** An error no longer leaves the store locked, and circuits without AND gates can be stored (#43).
- **Threads.** Threads that wait for each other no longer miss a signal or wake up without one, which could stop a run or let it go wrong. Free memory blocks are joined correctly (#44).
- **Damaged input.** Short or damaged schedules, buffers and circuits give an error; the program read past their end. `regint` numbers that grow too large wrap round in a defined way (#45).
- **Compiler errors.** Five faults in the compiler now give a clear `CompilerError` instead of a Python error (#46).

## [0.2.0] - 2024-05-31

### In short

The first open release. It adds the parts that private neural networks need.

### Added

- Garbled circuits can be made in advance.
- Offline material can be stored in MySQL.
- Many numbers can be rounded at once (parallel truncation), and ReLU, the most common activation function of neural networks, uses a mix of numbers and bits.
- Libraries for machine learning and for small graphs, with example neural networks.
- The older input and output functions can use the database.

### Fixed

- Large programs run.
- Large vectors can be opened.
- Players need less memory.

## [0.1.0] - 2023-05-11

- The start of FANNG-MPC, based on SCALE-MAMBA.

[0.5.0]: https://github.com/Crypto-TII/FANNG-MPC/pull/107
[0.4.0]: https://github.com/Crypto-TII/FANNG-MPC/pull/106
[0.3.0]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.2.0...develop
[0.2.1]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.2.0...master
[0.2.0]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/Crypto-TII/FANNG-MPC/releases/tag/v0.1.0
