# FANNG-MPC: software engineering plan

Started 2026-12-11
Branch `feature/7-docker-architecture-cleanup-macos` (local).
Source of the decisions: `architecture/claude/plans/PLANS.md` (reviewed by a skeptic pass; decisions at the end).

This document is the work list. Each section is one parent issue. Each sub-issue says what it delivers, how we know it is done, and its status. The work follows it in order; each status and evidence link is updated as it goes.

## How we work

- **One sub-issue, one commit; one branch per parent issue.** Each parent issue has a local branch `feature/<issue>-<short-name>`, cut from `feature/7-docker-architecture-cleanup-macos`. Each sub-issue is one commit on it, and the commit message starts with the sub-issue id (for example `#7`).
- **Stabilization per parent issue.** When all of a parent issue's sub-issues are done and their checks pass, the parent issue is stabilised:
  - re-run every "Done when" on the final state;
  - write the parent issue report;
  - review the change.

  Then `feature/7-docker-architecture-cleanup-macos` is fast-forwarded to the parent issue branch, locally. No tags, no push, no remote merge.
- **Done means a check that can fail.** Every sub-issue has a "Done when" that is a command and its output, kept in `architecture/claude/evidence/<sub-issue>.md`: the raw output first, then a short note.
- **Testing happens only on maia** (`maia.crypto.tii.ae`), always in Docker, and maia is left as found.
  - Everything created there is named `fanng-claude-*`: one folder `~/fanng-claude-tmp`, a dedicated build engine, its images, containers, volumes and networks.
  - Before the first run, maia's state is recorded; after the last, everything created is removed and the two records are compared.
  - No published ports, no `sudo`, no system changes.
- **Never stall.** Long runs go to the background with a hard `timeout`. They are checked at intervals and stopped when their time is up.
- **No protocol change, no weaker security, no weaker test.** Every clean-up is measured against the baseline.
- **Smallest complete change.** Nothing added that a sub-issue does not ask for.
- **Deletions** only where the plan allows them (CMake build, Rust runtime crate, datasets).
- **Test mode is labelled.** The image says so at startup; secure defaults are a separate, later decision.

## Status key

`todo` · `doing` · `blocked (reason)` · `done (evidence link)`

---

## Dockerization

Goal: build and run FANNG-MPC (compile a program, run the players, optional MySQL) with Docker only, no host installation.

| Sub-issue | Delivers | Done when | Status |
|---|---|---|---|
| maia snapshot | A record of maia's state before any change: CPU flags, Docker version, containers, images, volumes, networks, build engines, home folder. A clean-up script that removes only `fanng-claude-*`. | The snapshot is recorded, and maia shows avx, bmi2, adx, aes and pclmulqdq. | done ([evidence](evidence/10-maia-snapshot.md)) |
| Image | `Dockerfile` (Ubuntu 20.04, MPIR 3.0.0, OpenSSL 1.1.1g, Crypto++ 8.2.0, Catch2 2.13.10, Python 2.7 + numpy, Rust from `rust-toolchain`), `docker/entrypoint.sh` (CPU check, test-mode banner, `FANNG_SET`), `.dockerignore`. Source unchanged. | The image `fanng-claude:testmode` builds on maia with every download checked by checksum, and `docker run … Player.x` prints its usage. | done ([evidence](evidence/7-docker-image.md)) |
| Baseline | What passes on unmodified master today: test set 1 with `test_all`, and the unit tests `Test-Serialization`, `Test-Choicebits`, `Test-GC_Storage` (expected to fail without MySQL). | The baseline record lists each test with pass/fail and the raw log. | done ([evidence](evidence/7-baseline.md): 31 pass, 12 fail on compiler bugs already on master) |
| [#8](https://github.com/Crypto-TII/FANNG-MPC/issues/8) MySQL | A compose profile `db`: MySQL 8.4 LTS pinned by digest, internal network only (no published port), a `StorageConfig` for MySQL, `database/` schemas loaded at start. | `Test-GC_Storage` and `Scripts/test_DB.sh` pass in containers. | doing: compose profile committed (01d6edc); the long MySQL run is on maia |
| Two parties, two containers | A compose profile with one container per player; `NetworkData.txt` written per run with the service names; test certificates only. | A 2-party run of `test_all` across two containers gives the same result as #7. | done ([evidence](evidence/7-two-parties.md), 563b5c4, 1766014) |
| README | A "Run with Docker" section: build, run a test set, run two parties, the test-mode warning. | The commands in the README are the ones that passed in #7. | done ([evidence](evidence/7-readme-docker.md), 06b32d2) |
| [#10](https://github.com/Crypto-TII/FANNG-MPC/issues/10) Leave maia as found | Clean-up script run; before and after records compared. | The after record matches the snapshot (except a timestamp). | todo |

## Code clean-up

Goal: a code base that is easier to build and to read, with no protocol change. Starts after the baseline.
Each sub-issue is proved three ways:
- the same baseline results;
- byte-identical `.bc`/`.sch` files for compiler and script changes;
- identical outputs from a `-DDETERMINISTIC` debug build for C++ changes (never shipped).

| Sub-issue | Delivers | Done when | Status |
|---|---|---|---|
| `.gitignore` | Build outputs ignored (`*.o`, `*.a`, built `*.x` except the `Player.x`/`Setup.x` wrappers, `target/`, `Programs/*/*.bc,.sch,.asm`, `CONFIG.mine`); `Assembler/tests/*.asm` stays tracked. | After a build, `git status` shows no build outputs, and `git ls-files` loses nothing. | done ([evidence](evidence/7-gitignore.md)) |
| Test switches | Each `src/config.h` test macro becomes `#ifndef X / #define X <same value>`; `Scripts/test_DB.sh` passes `-D` instead of editing `config.h` with `sed`. Defaults unchanged. | `g++ -E` of `config.h` is identical before and after; #7 and #8 results unchanged. | done ([evidence](evidence/7-test-switches.md); test_DB part in #8) |
| One set of CPU flags | `ARCH` can be set once in `CONFIG.mine`; `src/Makefile`, `Test/Makefile` and the Rust build read it. Default unchanged. | Same baseline; `make -n` shows the same flags as before. | done ([evidence](evidence/7-cpu-flags.md)) |
| Safer test scripts | `run_tests.sh` takes a range of sets; the `kill -9` in `Scripts/run-common.sh` hits only our own player processes. | `run_tests.sh 1 1` runs set 1 only; the kill no longer matches other users' processes (shown with `pgrep -u`). | done ([evidence](evidence/7-test-scripts.md)) |
| One install script | `install-dependencies.sh` and `setup-project.sh` become one script, with no `~/.bashrc` append; the installation guide points to Docker first. | `bash -n` passes; the guide's commands match the script. | done ([evidence](evidence/7-install-script.md)) |
| Remove the stale CMake build | `src/CMakeLists.txt` deleted, and `cmake-modules/` if only it uses them. | Nothing else references them (`grep`); same baseline. | done ([evidence](evidence/7-remove-cmake.md)) |
| Remove the Rust runtime path | The Cargo crate `src` (`src/Cargo.toml`, `src/build.rs`, `src/src/`) leaves the workspace; `Player.x`/`Setup.x` lose the `USE_RUST` branch. `scasm` stays. | `cargo build --locked -p scasm` still builds; same baseline. | done ([evidence](evidence/7-remove-rust-runtime.md)) |
| Datasets out of the tree | The MNIST/CIFAR PNGs under `pytorch-implementations/` replaced by a download script; history unchanged. | The script re-creates the same files (checksum list); the notebooks' paths still resolve. | done ([evidence](evidence/7-datasets.md)) |

Clean-up verification (all of it together, on maia): [evidence](evidence/7-cleanup-verification.md).

## Architecture page

Goal: one human-readable page that explains what FANNG-MPC does and how the code is laid out, made with diagram-design (self-contained HTML with inline SVG), in `architecture/index.html`.

| Sub-issue | Delivers | Done when | Status |
|---|---|---|---|
| Fact sheet | `architecture/FACTS.md`: every claim the page makes, each tied to the paper section or the file and line it comes from; instructions checked against `Compiler/instructions.py` and `src/Processor/Instruction.cpp`. | Every page claim has a source line in the fact sheet. | done ([FACTS.md](FACTS.md), 12e28d3) |
| Diagrams | Three figures: system design (who does what, offline vs online), compile-and-run pipeline (folders), ReLU with batched truncation. Preprocessed material (store → load → use) is a table instead, since a table says the same. | `self_check.py` and `verify_geometry.py` pass for each figure, and each figure was looked at rendered. | done ([evidence](evidence/7-architecture-page.md), 80bfad7) |
| Page | `architecture/index.html`: the parts listed in PLANS.md Plan 3, including "paper vs code as committed", results summarised with a link to the paper, and the graphify appendix. | Opens with no script errors, no dead links, no sideways scroll at 390 px, light mode; screenshot reviewed. | done ([evidence](evidence/7-architecture-page.md), 80bfad7) |
| Keep it current | The page's "How to run" and "Known limits" follow the Docker and clean-up work. | Updated after the README section and after the clean-up. | done ([evidence](evidence/7-how-to-run.md), 325e7bc) |

Style: the PetalGuard palette (petalguard.tii.ae: navy ink, violet accent, Geist), on this page only.

## macOS (Docker on Mac)

Goal: run FANNG-MPC on a Mac through Docker Desktop. No native port.

| Sub-issue | Delivers | Done when | Status |
|---|---|---|---|
| [#9](https://github.com/Crypto-TII/FANNG-MPC/issues/9) Mac guide | `docker/MACOS.md`: Docker Desktop settings (Rosetta), `--platform linux/amd64`, the entrypoint's CPU check, and what to do if AVX, BMI2 or ADX is missing under emulation. | It is run once on a Mac and the result (pass, or the missing flag) is written into the guide. | written (85ef533); waits for a run on a Mac |

## Order

1. Docker: snapshot → image → baseline
2. Clean-up
3. Docker: MySQL (#8) → two parties → README section
4. Page update
5. macOS (#9)
6. Leave maia as found (#10)

Fact sheet, diagrams and page run first, while maia is blocked.

At the end of each parent issue: a short report (evidence first), then a review before anything is pushed.

## Plan 2 (2026-12-11)

Parent issues #11 to #22 and their sub-issues are in [plans/PLAN-2.md](plans/PLAN-2.md). Branch rules changed with it: parent issues are cut from `develop` (bug fixes from `master`), and commits follow Conventional Commits with the issue number at the end.
