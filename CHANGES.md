# Changes

This file lists what each release brings to users. It follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/). From 0.2.1 on, each release is squashed into `master` and tagged there (the 0.1.0 and 0.2.0 tags sit on their own release commits); see the [releases](https://github.com/Crypto-TII/FANNG-MPC/releases). Small fixes between releases are not listed here.

## [Unreleased]

### Added

- `Player.x -mode offline` makes a batch of material and stores it in MySQL or files; `-mode online` only uses it and never starts the offline engine. Garbled circuits are included. `-mode all`, the default, works as before. Guide: `MD-Files/offline-online.md`.
- Online runs can use the matrix triples of the FANNG-MPC-Converter.
- A run prints how much offline material it used, as options for the next `-mode offline` run.
- `Mock-Material`, a test program that writes mock material of every type, right or with one wrong share.
- Test cases C7, C8 and C9 for offline and online runs.
- Docker image for x86-64 (Ubuntu 20.04, pinned toolchains) that builds the whole stack in test mode, with a CPU-flag check at start-up.
- Docker Compose profiles: MySQL 8.4 for the storage tests, and two parties in two containers.
- Guide for macOS (Docker Desktop with Rosetta), with a one-minute CPU-flag check, in `MD-Files/macos-docker.md`.
- Test cases C1–C6, each one command (`docker/run-case.sh`), with a mock converter that writes matrix triples and a program that checks them; C5 runs the real converter, fed by mock dealers.
- Image for the FANNG-MPC-Converter, pinned by release tag and commit, built only when asked.
- GitHub Actions: on pull requests a short set plus C3 and C4; C1 and C2 weekly.
- One install script for a native Ubuntu 20.04 set-up, with the same pinned versions and checksums as the image.
- Architecture page: system design, compile-and-run pipeline, ReLU with batched truncation, how to run, known limits and how we develop.

### Changed

- A database made before this version needs `database/upgrade-material.sql` once.
- Less memory and less work at run time: memory grows with use, secret-integer registers are made only when used, large openings copy no shares.
- `compile.sh` rebuilds only the runtime files whose source, headers or flags changed; no `make clean` needed.
- `Player.x` and `Setup.x` stop at start if the CPU lacks AES-NI, PCLMUL, SSE4.1, AVX, BMI2 or ADX.
- Local keys, certificates, passwords and triple files stay out of the images; a docs change reuses the compiled layers.
- Datasets are downloaded by a script with checksums instead of being kept in the repository.
- Test scripts fail when any player fails or a result is wrong. `test_32.sh`, `test-n-10.sh` and `run_unit_tests.sh` are now `Scripts/test.sh 32`, `Scripts/test.sh n-10` and `Scripts/test.sh unit`.
- The test database keeps no binary log.

### Removed

- Compiler modules that could not be imported are gone (`oram`, `path_oram`, `circuit_oram`, `gs`, `dijkstra`, `machine`, `permutation`, `NotUsed`, `GC`).

### Fixed

- Two threads no longer load the same matrix triples from the database.

## [0.2.1] - to be released

### Changed

- `-min` and `-max` need three values each. A choicebits file must be empty or hold exactly 128 bits.

### Fixed

- Programs that use a prefix-OR (`or_op`, `mul_op`, `xor_op` through `PreOpL`) compile again.
- `test_vector` and `test_count` pass.
- The unit tests `Test-Serialization`, `Test-GC_Storage` and `Test-Choicebits` compile again.
- Several outputs that were silently wrong are right: batched openings, field shifts, `sfix.conv` of a secret integer, matrix truncation, and preprocessed shares used by two threads.
- File and database input/output stops with an error on a missing file or a channel that is not open.

### Security

- Commitments copied from another player are rejected, CBC-MAC absorbs whole blocks, and messages from other players are checked for length and range.

## [0.2.0] - 2024-05-31

- See the [v0.2.0 release](https://github.com/Crypto-TII/FANNG-MPC/releases/tag/v0.2.0).

## [0.1.0]

- First public release. See the [v0.1.0 tag](https://github.com/Crypto-TII/FANNG-MPC/tree/v0.1.0).

[Unreleased]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.2.0...develop
[0.2.1]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.2.0...master
[0.2.0]: https://github.com/Crypto-TII/FANNG-MPC/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/Crypto-TII/FANNG-MPC/tree/v0.1.0
