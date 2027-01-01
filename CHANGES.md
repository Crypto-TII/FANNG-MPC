# Changes

This file lists what each release brings to users. From 0.2.1 on, each release is squashed into `master` and tagged there (the 0.1.0 and 0.2.0 tags sit on their own release commits); see the [releases](https://github.com/Crypto-TII/FANNG-MPC/releases). Small fixes between releases are not listed here.

## Unreleased

- Docker image for x86-64 (Ubuntu 20.04, pinned toolchains) that builds the whole stack in test mode, with a CPU-flag check at start-up.
- Docker Compose profiles: MySQL 8.4 for the storage tests, and two parties in two containers.
- Guide for macOS (Docker Desktop with Rosetta), with a one-minute CPU-flag check, in `MD-Files/macos-docker.md`.
- Test cases C1–C6, each one command (`docker/run-case.sh`), with a mock converter that writes matrix triples and a program that checks them; C5 runs the real converter, fed by mock dealers.
- Image for the FANNG-MPC-Converter, pinned by release tag and commit, built only when asked.
- Local keys, certificates, passwords and triple files stay out of the images; a docs change reuses the compiled layers.
- GitHub Actions: on pull requests a short set, the unit tests and the assembler check, plus C3 and C4; on `develop`, weekly and on demand also C1 and C2.
- One install script for a native Ubuntu 20.04 set-up, with the same pinned versions and checksums as the image.
- OpenSSL 3.5, the long-term release supported until April 2030, in place of 1.1.1. On a native set-up, run `installation/setup-project.sh` again. Certificates with RSA keys below 2048 bits or SHA-1 signatures are now refused; the test certificates are fine.
- Datasets are downloaded by a script with checksums instead of being kept in the repository.
- Architecture page: system design, compile-and-run pipeline, ReLU with batched truncation, how to run, known limits and how we develop.

- Less memory and less work at run time: memory grows with use, secret-integer registers are made only when used, large openings copy no shares.
- `compile.sh` rebuilds only the runtime files whose source, headers or flags changed; no `make clean` needed.
- `Player.x` and `Setup.x` stop at start if the CPU lacks AES-NI, PCLMUL, SSE4.1, AVX or BMI2.
- Test scripts fail when any player fails or a result is wrong, also the database and file tests (`test_DB.sh`, `test_FS.sh`). `run_tests.sh` names the test sets that failed and returns an error. `test_32.sh`, `test-n-10.sh` and `run_unit_tests.sh` are now `Scripts/test.sh 32`, `Scripts/test.sh n-10` and `Scripts/test.sh unit`.
- `Scripts/test.sh unit` runs every unit test that needs no database, except two heavy ones, and each one fails on a wrong value.
- `make test` stops on compile errors, and rebuilds the library and the unit tests when a source, a header or a flag changed.
- The test database keeps no binary log.
- Compiler modules that could not be imported are gone (`oram`, `path_oram`, `circuit_oram`, `gs`, `dijkstra`, `machine`, `permutation`, `NotUsed`, `GC`).

## 0.2.1 (to be released)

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
- The same now holds for stored garbled circuits and daBits. The players check that they loaded the same rows before they use them (#40).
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

## 0.2.0 (May 31, 2024)

- See the [v0.2.0 release](https://github.com/Crypto-TII/FANNG-MPC/releases/tag/v0.2.0).

## 0.1.0

- First public release. See the [v0.1.0 tag](https://github.com/Crypto-TII/FANNG-MPC/tree/v0.1.0).
