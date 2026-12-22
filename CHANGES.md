# Changes

This file lists what each release brings to users. From 0.2.1 on, each release is squashed into `master` and tagged there (the 0.1.0 and 0.2.0 tags sit on their own release commits); see the [releases](https://github.com/Crypto-TII/FANNG-MPC/releases). Small fixes between releases are not listed here.

## Unreleased

- Docker image for x86-64 (Ubuntu 20.04, pinned toolchains) that builds the whole stack in test mode, with a CPU-flag check at start-up.
- Docker Compose profiles: MySQL 8.4 for the storage tests, and two parties in two containers.
- Guide for macOS (Docker Desktop with Rosetta), with a one-minute CPU-flag check, in `MD-Files/macos-docker.md`.
- Test cases C1–C6, each one command (`docker/run-case.sh`), with a mock converter that writes matrix triples and a program that checks them; C5 runs the real converter, fed by mock dealers.
- Image for the FANNG-MPC-Converter, pinned by release tag and commit, built only when asked.
- Local keys, certificates, passwords and triple files stay out of the images; a docs change reuses the compiled layers.
- GitHub Actions: on pull requests a short set plus C3 and C4; C1 and C2 weekly.
- One install script for a native Ubuntu 20.04 set-up, with the same pinned versions and checksums as the image.
- Datasets are downloaded by a script with checksums instead of being kept in the repository.
- Architecture page: system design, compile-and-run pipeline, ReLU with batched truncation, how to run, known limits and how we develop.

## 0.2.1 (to be released)

- Programs that use a prefix-OR (`or_op`, `mul_op`, `xor_op` through `PreOpL`) compile again.
- `test_vector` and `test_count` pass.
- The unit tests `Test-Serialization`, `Test-GC_Storage` and `Test-Choicebits` compile again.

## 0.2.0 (May 31, 2024)

- See the [v0.2.0 release](https://github.com/Crypto-TII/FANNG-MPC/releases/tag/v0.2.0).

## 0.1.0

- First public release. See the [v0.1.0 tag](https://github.com/Crypto-TII/FANNG-MPC/tree/v0.1.0).
