# Changelog

All notable changes to FANNG-MPC, release by release. The form is [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow [Semantic Versioning](https://semver.org/):

- **patch** (0.2.x): fixes only. If a fix affects programs or stored data, the upgrade notes say so.
- **minor** (0.x.0): new features; before 1.0.0 it may also change behaviour, listed under *Changed* or in the upgrade notes.
- **major**: from 1.0.0 on, changes that break programs or stored data.

Each entry is one effect a user can notice, with its issue. Every release has a tag, a section here and the same text as [release notes on GitHub](https://github.com/Crypto-TII/FANNG-MPC/releases). Security fixes are under *Security* and say who is affected and what to do.

## Next feature release (planned as 0.5.0)

### Upgrade notes

- GMP takes the place of MPIR. On a native set-up, first save `CONFIG.mine`, `Data/` and `Cert-Store/`: `installation/setup-project.sh` overwrites them with defaults, test keys and test certificates. Run it, put your files back, load `installation/export-variables.txt` in a new shell, then run `make clean` and build again.
- All players must run this version: the base OTs are not compatible with older ones.
- Builds for `-mode offline` and `-mode online`, and every build for real data, also need `-Dreturn_dpf_zero=0` (#99).
- Key files of an older version keep their old mode: run `chmod 600 Data/*.key` (#101).
- The matrix triple types 777780 to 777789 now belong to LeNet. If you made your own types with these numbers, as the old guide showed, give them numbers from 777790 in `src/Converter/Base_Triple.cpp`, `Compiler/offline_triple_lib.py` and the column `CHANNEL` of the table `share` (#100).
- `sfix.Matrix(rows, columns, x)` now uses `x` as the memory address. Remove a third argument that is not meant as an address, for example `0`, and compile again (#105).

### Added

- `Compiler/dpf_lib.py`, experimental: table lookup and array write at a secret place, equality and comparison of `sint`, with distributed point functions (DPFs). For two players with full threshold only (#99).
- Two instructions for it, `MASKDPF` and `EVALDPF` (#99).
- The players make the DPF items themselves with `-mode offline -dpfs` and `-dpf-masks`, up to 10 bits. `Mock-Material`, as a test dealer, makes them up to 20 bits (#99).
- A switch `return_dpf_zero` in `src/config.h`, on by default like the other test switches: then secret indexes are opened. `-mode offline` and `-mode online` need it at 0, so add `-Dreturn_dpf_zero=0` to the flags of such a build (#99).
- A LeNet demo on a picture, the whole flow with one command: three dealers make the matrix triples with FANNG-MPC's own offline phase, the converter turns them into shares, two players run the network, and plain Python checks the scores. In one container (`docker compose run --rm demo-lenet <picture>`) or with each party in its own (`docker/demo-lenet.sh <picture>`), guide `MD-Files/lenet-demo.md` (#100).
- `PlayerKeyGen.x` builds again, with `make keygen`: the players of a full threshold set make their FHE and MAC keys with MPC, without a dealer that sees them all. The oblivious transfers and triples of the key generation are checked, and so are the values that the players broadcast; a failed check stops the run with an error. Only the owner of the key files can read them. Experimental, tested with two and three players (`MD-Files/keygen.md`, #101).
- `Compiler/permutation_lib.py` has a second way to shuffle, with Waksman networks. For 128 elements and two players who give permutations it takes 4 rounds and about 1/100 of the material of the first one. It needs no long prime. `Shuffle(n, method='auto')` picks the cheaper method. The run stops if a player gives a wrong control bit (#103).
- The same library sorts rows by a secret key, with equal keys in the order they had (`sort_by_key`), and rotates data by a secret offset (`rotate`) (#103).
- With Shamir sharing, three players, threshold one and a prime of more than 80 bits, a third way to shuffle: pairs of players move the shares, and a tag on every value shows if one of them cheats. 13 rounds and about n multiplications per column of n values. `auto` takes it where it can (#103).
- A fourth way to shuffle, `Shuffle(n, 'matrix')`: each of enough players gives a permutation matrix, which is checked, and the data is multiplied with it. It moves data in one round per player, for up to 512 rows, and needs more material than the Waksman networks. With `dealers=True`, on two players with full threshold and one MAC key, it takes the matrix triples of trusted dealers from the table `share`, of the new types 777770 and 777771. `auto` never takes dealers' triples unless you ask for it (#103).
- Shuffles can be made in an offline run: `-mode offline -shuffles 128:10` makes and checks ten secret orders of 128 elements, and `Shuffle(128, 'stored')` takes one of them in an online run, without communication. Each is used once. Experimental, like both modes (#103).
- `Programs/bench_shuffle` measures the cost of each shuffle method (#103).
- A troubleshooting page (`MD-Files/troubleshooting.md`), an index of all guides at the top of the README, and an architecture page that shows the offline and online runs (#84).
- Guide to writing programs, with ten examples: `MD-Files/mamba-language-guide.md` and `Programs/guide_*`. `Scripts/test.sh guide` runs them and compares the output with the page (#82).
- What to set before real use, with a table of the test sets (`MD-Files/security-settings.md`), and how to report a weakness (`SECURITY.md`) (#83).

### Changed

- GMP 6.3.0 replaces MPIR 3.0.0, which is no longer maintained. `yasm` is no longer needed. Programs and material do not change.
- `Programs/matrix_triples_generation` makes random triples instead of ones, for LeNet with one input channel, and writes them to the channels 777780 to 777784, or 777785 to 777789 with `LENET=small` (#100).
- The base OTs use the P-256 curve of OpenSSL. The time of its multiplication does not depend on the secret number, as it could with Crypto++, which is no longer needed. Players of an older version cannot run together with this one.

### Security

- `Setup.x` writes the key files so that only their owner can read them (mode 0600), as `PlayerKeyGen.x` does (#101).
- `PlayerKeyGen.x` makes as many MAC keys as a short prime needs. It always made one, which is too weak for primes of 80 bits or less. Make new keys if you used it for such a prime (#101).

### Fixed

- Plain `make` no longer calls itself for ever when a documentation folder is missing, as in the Docker image.
- `Player.x` refuses a `-min` that the offline phase can never reach, for example more than 100,000 squares. Before, the program waited for ever without a message.
- `sfix.Matrix(rows, columns, address)` uses the memory at `address`. Before, it ignored the address without an error, so a program could read other values (#105).

## Security release (planned as 0.4.0)

One MAC key for everything saved between runs. The attack is described in [Off-Key: Inconsistent MAC Keys Compromise Privacy in SPDZ-Family MPC, ePrint 2026/2533](https://eprint.iacr.org/2026/2533) by Marcel Keller, Sela Navot and Nirvan Tyagi, whom we thank for the report ([#93](https://github.com/Crypto-TII/FANNG-MPC/issues/93)).

### Upgrade notes

- **Sets with MACs or OT: all players must make new keys** with `python2 Scripts/install-mac-key.py <i> --new`, or with `--replace` and a new share from the dealers, also when no run ever failed. `Player.x` cannot see that an older version used a key.
- The same sets: delete everything that an older version stored: `Data/Memory-P<i>`, files with shares (`output_shares`), batches, garbled circuits, daBits and the rows of the table `share`. Then start with `-memory empty` ([all steps](MD-Files/keys-between-runs.md#what-to-do-when-you-upgrade)).
- Full threshold sets: a file that `input_shares` reads needs a line that names the MAC keys. `output_shares` writes it; files of an older version are refused.
- Full threshold sets: bounded random values that `OSRAND` stored with an older version are refused, by `LOADSRAND` and also by `OSRAND`, which does not add to them. Delete them (table `share`, the channel is the bound) and make new ones. `OSRAND` now also takes one fresh triple per MAC key and value.
- A database for a set with a small prime needs the procedure `InsertBatchData` of `database/schema-io.sql` again.

### Security

- Every program, on sets with active security: opened values were checked only after about 100,000 openings and at the end of a tape. A player that changed an opened value could read a secret from a later opening, also in comparisons, truncations (every `sfix` product has one) and conversions. Now every opening is checked before the program uses it. Compile and build again ([details](MD-Files/revealing-values.md)).
- Sets with a prime below 64 bits, programs that convert between `sint` and `sbit` or `sregint`: making the daBits also opened them, so every player could read the converted values. Now only the values that are checked are opened. Delete stored daBits and make new ones.
- daBits by cut and choose: the parameters left out that any bucket can be the bad one, and gave 2^-37 instead of 2^-40 in one case. They are corrected, the shuffles are uniform, and all checks run before the daBits are used. Delete stored daBits and make new ones.
- Full threshold sets, stored shares that were made by dealers or under another MAC key: when the check of the loaded rows failed, it showed a sum of them, which says something about bounded random values. Now the key is tested first on uniform values stored for that purpose, and sets with several MAC keys get one test per key (#93).
- Full threshold sets, runs that use secrets of an earlier run (`-memory old`, stored triples, daBits or batches): a player that changed its share of the MAC key between two runs could read such a secret from the MAC check. Every run encrypted the MAC keys again. Now the first run keeps them in `Data/MacBinding-<i>`, and every later run uses this copy. New keys (`Scripts/install-mac-key.py`, `Setup.x`) delete it, so all players need new keys together (#94).
- The same sets: when `Data/MacBinding-<i>` is lost, no new one is made for the same key share: all players need new keys (#94).
- The same sets: `Data/Memory-P<i>`, stored batches and files with shares (`output_shares`) now name the encrypted MAC keys they were made under. A run with others, or with files of an older version, refuses them before it opens what they hold. Shares stored through the MySQL or your own I/O version have no such name (#95).
- The same sets: the players compare the encrypted MAC keys before an online run too (#95). With three or more players, they also check in the first run that all have received the same ones (#93).
- The memory is saved before a run counts as ended, and a memory file is never half written (#95).
- Sets with OT (full threshold, Q2, Shamir with many players), runs that load garbled circuits or daBits of an earlier run (`LOADGC`, `LOADDABIT`): a player that changed its choice bits between two runs could read single shares when bits of both runs were added and opened. Only its own check saw it, not the one of the other players. Now the base OTs of the first run are kept with the choice bits in `Data/choicebits-P<i>`, and every later run makes its seeds from them and a fresh random value of all players (#93).
- Sets with OT but no MACs (Q2, and Shamir with many players): a normal run that failed, was killed or lost a connection now ends the choice bits too, as it already ended the MAC keys on full threshold sets (#95).
- Full threshold sets, every run: a player could end the proof of the encrypted MAC keys after its first round, and the others went on with a proof of 16 bits instead of 128. Now the run stops (#93).
- Programs that use `dijkstra_optimized` of the graph library, on every set: the players saw the order in which the vertices were visited, which depends on the secret weights. The permutation that should hide it was an empty placeholder. Now every call puts the graph in a new secret order first. Compile such programs again. They now need a prime of 107 bits or more and run only in the main thread. The program must still check that weights which a player enters are from 0 to 99999 ([why](MD-Files/mpc-graph-lib.md#limits)).

### Added

- `Compiler/permutation_lib.py` shuffles secret vectors and matrices in an order that no player knows, and applies, inverts and combines secret permutations. It needs a long prime: 97 bits for 16 elements, 118 for 1024. Guide: `MD-Files/permutation-lib.md` (#98).

### Fixed

- `dijkstra_optimized` gave wrong results for most graphs, also symmetric ones: when two vertices changed places, their columns and results stayed behind. The result is now a list of `sint` only, and the weights that go in are not changed.
- Shares stored in MySQL on sets with several MAC keys keep all their MACs; only the last one was stored (#93).
- Sets with a small prime (20, for example) no longer spend many minutes at every start on the parameters for daBits (#96).

## [Unreleased]

Planned as 0.3.0: runs from a Docker image, separate offline and online runs, less memory.

### Upgrade notes

- A database made before this version needs `database/upgrade-material.sql` once.
- Sets with MACs or OT: runs that failed before this version left no mark. If you are not sure that every earlier run ended well, make new keys once (`MD-Files/offline-online.md`).
- `-min` and `-max` need three values each, for example `-max 10,10,10`.
- `Player.x` and `Setup.x` need a CPU with AES-NI, PCLMUL, SSE4.1, AVX and BMI2, and stop at start without them.
- `test_32.sh`, `test-n-10.sh` and `run_unit_tests.sh` are now `Scripts/test.sh 32`, `Scripts/test.sh n-10` and `Scripts/test.sh unit`.
- The datasets are no longer in the repository; a script downloads them.
- The PyTorch notebooks (LeNet and Pruned ResNet) need Python 3.10 or 3.11, no longer 3.8: run `pip install -r requirements.txt` again in a new environment (#102).
- OpenSSL 3.5 takes the place of 1.1.1. On a native set-up, first save `CONFIG.mine`, `Data/` and `Cert-Store/`: `installation/setup-project.sh` overwrites them with defaults, test keys and test certificates. Run it again and put your files back. Certificates with RSA keys below 2048 bits or SHA-1 signatures are refused; the test certificates are fine.

### Added

Offline and online runs ([#64](https://github.com/Crypto-TII/FANNG-MPC/issues/64), guide `MD-Files/offline-online.md`)

- `Player.x -mode offline` makes a batch of material; `-mode online` only uses it and never starts the offline engine. `-mode all`, the default, works as before, except for the rules about old keys on sets with MACs or OT (see *Security*) (#68, #70–#74).
- Before an offline or online run uses any material, the players compare their options, `-memory` included, and stop when something differs (#68).
- Both modes refuse a build with a test switch on or with `-DDETERMINISTIC` (#69).
- Both modes are experimental: one question about the security of garbled circuits that are made in advance is open, see the design page (#78).
- All material is covered: triples, squares, bits, input masks, mod-2 triples, daBits (primes of at least 64 bits), shared bits, AND triples and garbled circuits (#70–#74).
- Storage in MySQL or in files. Each block is encrypted, with a key that stays in `Data/`, taken once and erased before use. A block that was changed or moved is refused, and `Player.x` warns when the MySQL binary log is on (#66, #67).
- After a run that did not end cleanly, the batch is refused, and on sets with MACs or OT the keys too (#68).
- Online runs can use the matrix triples of the FANNG-MPC-Converter; `Scripts/install-mac-key.py` installs its MAC keys, and refuses sets that do not have exactly one MAC key (#75).
- A run prints how much offline material it used, as options for the next `-mode offline` run (#76).
- `Mock-Material`, a test program that writes mock material of every type, right or with one wrong share (#69).
- Test cases C7, C8 and C9, and a design page with the sizes of stored material (#65, #77, #78).

Docker, tests and documentation

- Docker image for x86-64 (Ubuntu 20.04, pinned toolchains) that builds the whole stack in test mode, with a CPU-flag check at start-up (#7).
- A demo with one command: `docker compose run --rm --build demo` builds the image, runs the tutorial with three players and checks every result. After a native installation: `Scripts/demo.sh` (#80).
- Docker Compose profiles: MySQL 8.4 for the storage tests, and two parties in two containers (#7, #8).
- Test cases C1–C6, each one command (`docker/run-case.sh`), with a mock converter and a program that checks its triples; C5 runs the real converter, fed by mock dealers (#19, #24).
- A demo of the whole chain in one container: test dealers and the FANNG-MPC-Converter make matrix triples, and two players use them in a convolution with ReLU, every value checked. Build its images first (`MD-Files/test-cases-and-converter.md`), then `docker compose run --rm demo-converter`. It is also test case C10 (#17).
- Image for the FANNG-MPC-Converter, pinned by release tag and commit, built only when asked (#18).
- GitHub Actions: on pull requests a short set, the unit tests and the assembler check, plus C3 and C4; on `develop`, weekly and on demand also C1 and C2; weekly and on demand also the offline and online runs (#21, #77).
- One install script for a native Ubuntu 20.04 set-up, with the same pinned versions and checksums as the image (#7).
- Guides for macOS (`MD-Files/macos-docker.md`) and for the test cases and the converter (#9, #23).
- Architecture page: system design, compile-and-run pipeline, ReLU with batched truncation, known limits and how we develop (#7).
- Guide to how the project is built, `architecture/software-factory/`: what `fix`, `feat` and the other keywords mean, branches, merges, version numbers and this changelog (#15).
- The README shows where to start and which docs are ours. The older pages (database set-up, libraries, neural networks, stored material) match the code, and their examples use the real names (#23).

### Changed

- Memory grows with use: `test_array` needs 0.14 GB per player instead of 3.7 GB. Secret-integer registers are made only when used, and large openings copy no shares (#50, #51).
- The Python compiler takes about half the time and gives the same assembler (#51).
- `scasm` takes time in proportion to the size of the program; the speed-up itself does not change the bytecode. `test_sigmoid`, `test_folding_lib` and `test_float` took over 35 minutes each on a busy server and now take less than two (#25).
- Updated packages: PyTorch 2.13.0, torchvision 0.28.0, IPython 8.39.0 and Matplotlib 3.7.5 for the notebooks, and `regex` 1.5.6 for the assembler. `scasm` and `wasca` no longer need `tracing-subscriber`, `atty` and the packages behind them: the output of `RUST_LOG` is now one plain line per message, without the tree, and the help text has no colours. The bytecode does not change. The unused `Assembler/Cargo.lock` is deleted: cargo reads the one in the main folder (#102).
- `compile.sh` rebuilds only the runtime files whose source, headers or flags changed; no `make clean` needed (#51).
- Players that wait for mod-2 triples or MAC keys continue as soon as they arrive (#51).
- Connecting waits 10 ms between attempts instead of keeping a core busy (#52).
- The switches in `src/config.h` can be set with `-D` in `EXTRA_FLAGS` (#7).
- OpenSSL 3.5, the long-term release supported until April 2030, in place of 1.1.1 (#7).
- `Player.x` prints a warning when it is built in test mode, which stays the default (#48).
- Local keys, certificates, passwords and triple files stay out of the images; a docs change reuses the compiled layers (#53).
- Test scripts fail when any player fails or a result is wrong, also the database and file tests (`test_DB.sh`, `test_FS.sh`). `run_tests.sh` names the test sets that failed and returns an error (#48).
- `Scripts/test.sh unit` runs every unit test that needs no database, except two heavy ones, and each one fails on a wrong value (#48).
- `make test` stops on compile errors, and rebuilds the library and the unit tests when a source, a header or a flag changed (#51).
- The test database keeps no binary log: the bounded randomness test takes 6 minutes instead of over 3 hours (#26).

### Removed

- Compiler modules that could not be imported: `oram`, `path_oram`, `circuit_oram`, `gs`, `dijkstra`, `machine`, `permutation`, `NotUsed`, `GC` (#49).
- Unused C++ classes, duplicate scripts, the stale CMake build and the Rust runtime crate; the runtime is the C++ one (#7, #49).
- Datasets from the repository tree (#7).

### Fixed

- Matrix triples are loaded and deleted in one transaction (#75, #40).
- The table files load on your own MySQL server: `database/setup-mpclib-database.sh` stopped at the first line of `schema-gc.sql` and made no garbled-circuit tables (#41).
- `get_next_matrix_triple_as_matrix` in `matrix_triple_lib.py` works; any program that called it did not compile. It and `get_specific_matrix_triple_as_matrix` give C its own number of rows, not the one of A (#41).
- `run-lenet.sh` and `run-pruned-resnet.sh` make empty input files for the other players, which stopped before (#19).
- With `-D`, the compiler keeps the code that writes registers used as one vector (#52).
- `relu` and `softmax` raise an error on an unknown option instead of returning nothing (#52).
- A Python `for` over a `Matrix` ends after its last row; it used to compile without end (#52).
- Messages over 2 GB stop with an error instead of being cut (#52).
- One-limb modular addition is right when the result overwrites an operand (#51).
- The `-DDEBUG` build compiles (#52).
- `scasm -O0` writes bytecode again; nearly every program stopped with `unimplemented instruction: nop` (#27).
- `invint` compiles; the compiler gave it registers of the wrong kind (#27).
- `cargo test -p scasm` passes, and fails when the output of the assembler changes (#27).
- `sums` and `sumc` add up all their inputs, also when each was written on its own. Before, the compiler and `scasm` knew only the first input and could drop or overwrite the others, and a sum of one value or none added two registers: results were wrong without an error. A size beyond the end of the vector is now a compile error (#27).
- `scasm` keeps vectors whole: a move of one element (`movs` from `x[1]`), or a vector used after a jump, could give a wrong result or an error. A conversion whose result is not used no longer removes the first instruction of the program (#27).
- `scasm` keeps a result in its register if a conditional jump reads it there; it could move the result, and the jump then read a register that nothing had written (#27).
- `scasm` no longer replaces a copy by its source if the source is written again: in a loop, `old.load_other(x)` before `x.load_other(x + 1)` gave the new `x`. A comparison before a jump had the same fault (#27).
- `scasm` no longer lets two openings overlap. An opening that used a value from before a `print` could start before another one had ended, and the values got mixed without an error. `scasm` now stops with an error if two openings overlap (#27).
- `scasm` keeps the order of two stores, and of a load and a store, when their addresses can be the same. After openings were merged, a later store could come first (#27).
- `scasm` keeps a pop from a stack if its result is not used. Each `while` or `for` loop over registers ends with one, and left a value on the stack that a later `pop` then got (#27). The Python compiler with `-D` does the same.
- `scasm` merges `ctriple` instructions only if they have the same size and no `loadct` or `ct_dyn` is between them. Before, triples were asked for before they were loaded (#27).

### Security

- Sets with MACs (full threshold) or OT (Q2, for example): after a run that failed a check, crashed or was killed, the normal mode also refuses the old MAC keys and choice bits, because a failed run can reveal them. `Scripts/install-mac-key.py <player> --new` makes new ones; a second run of the same player at the same time is refused. Players with different programs or `-memory` options stop before the keys are in use (#79).
- Error messages about the storage configuration name the line and never print its text, which can hold a password (#52).
- Sent and received shares are no longer dumped by debug code (#52).
- A missing `/dev/urandom` stops the program (#52).

## [0.2.1] - to be released

Fixes only. Everyone on 0.2.0 should upgrade: some outputs were wrong without an error, and checks on data from other players were missing.

### Upgrade notes

- Upgrade all players together: players of different versions cannot run together (#55).
- Then each player empties its `Data/choicebits-P<i>` and deletes garbled circuits stored with an older version. Old material does not work with this version (#55).
- `a[0] = sint(3)` on an `sfix` array or matrix now stores 3.0. Before, it stored the raw value, 3 / 2^20 (#37).
- Opening more than 600000 values at once stops with an error. Before, the results were wrong (#36).
- Truncations, comparisons and equality tests ask for a prime one bit larger. A program that only just fitted its prime stops with `Tape requires prime of bit length ...` (#37).
- All players must hold the same rows of stored shares, in the same order. If not, the run stops (#40).

### Changed

- The installation scripts link Crypto++ correctly ([pull request 4](https://github.com/Crypto-TII/FANNG-MPC/pull/4)).
- More documentation for the nix shell ([pull request 6](https://github.com/Crypto-TII/FANNG-MPC/pull/6)).

### Fixed

Programs that did not compile or run ([#11](https://github.com/Crypto-TII/FANNG-MPC/issues/11))

- `or_op`, `mul_op` and `xor_op` work through `PreOpL` again, a regression of 0.2.0; `test_vector` and `test_count` pass (#12).
- The unit tests `Test-Serialization`, `Test-GC_Storage` and `Test-Choicebits` compile (#13).

Results that were wrong without an error ([#35](https://github.com/Crypto-TII/FANNG-MPC/issues/35))

- Batched openings of several registers open every value; more than 600000 values at once stop with an error (#36).
- Constants ask for the right prime size, matrix truncation masks with the full size of the product, `sfix.conv` scales a secret integer once, and padding keeps the type of the matrix (#37).
- Field shifts, the equality gate on Q2 sets, `RANDFLOAT` per thread, the `CTRIPLE` opcode, and `EGC`, which now takes the circuit it is asked for (#38).
- FHE: plaintext addition reduces `p` to 0, the infinity norm counts negative coefficients, and parameter generation uses its NewHope argument (#39).
- Each online thread takes its own slice of the shares made in advance (#40).
- The same now holds for stored garbled circuits and daBits. With several threads, the players check that they hold the same number of rows before they use them (#40).
- Dividing a vector of `sfix` or `cfix` by public numbers gives the right values; single values were right before. A number divided by an `sregint` (`40 / t`) no longer computes `t / 40` (#86).

Crashes, lost output and undefined behaviour ([#41](https://github.com/Crypto-TII/FANNG-MPC/issues/41))

- Programs that compare single values and then vectors in one block compile (#87).
- File and database input/output stops with an error on a missing file or a channel that is not open, and keeps output that was not closed (#42).
- The circuit store frees its lock after an error; circuits without AND gates can be stored (#43).
- Waiting threads no longer miss or invent wake-ups, and memory blocks are merged correctly (#44).
- Reads past the end in the schedule, byte decoders, buffers and circuits stop with an error; `regint` arithmetic wraps in a defined way (#45).
- Five compiler paths give a clear `CompilerError` (#46).

### Security

Affects 0.1.0 and 0.2.0 ([#54](https://github.com/Crypto-TII/FANNG-MPC/issues/54)). Upgrade all players together.

- A commitment copied from another player is rejected (#56).
- The base OT takes its seed from the operating system, and the mod-2 triple check and opened bits are verified (#56).
- CBC-MAC absorbs whole blocks, and choice bits advance the generator (#55).
- Lengths, sizes and ranges of data from other players are checked, proof messages included (#57).
- Commitments are bound to the player who makes them, the broadcast check covers the sender and the length, and connections need TLS 1.3 (#57).
- After a failed MAC check the error says to make new MAC keys and to throw away the material made with the old key (#57).

## [0.2.0] - 2024-05-31

First open release.

### Added

- Garbled circuits made in advance (offline garbling).
- Offline material stored in MySQL.
- Parallel truncation, and ReLUs based on mixed circuits.
- MAMBA libraries for machine-learning blocks and for small graphs, with example neural networks.
- Database support for the older input/output.

### Fixed

- Large MPC programs run.
- Large vectors can be sent in openings.
- Less memory use.

## [0.1.0] - 2023-05-11

- Initial release of FANNG-MPC, based on SCALE-MAMBA.

[Unreleased]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.2.0...develop
[0.2.1]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.2.0...master
[0.2.0]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/Crypto-TII/FANNG-MPC/releases/tag/v0.1.0
