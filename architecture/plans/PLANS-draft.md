# FANNG-MPC: draft plans (before the skeptic review)

Branch: `feature/7-docker-architecture-cleanup-macos` (from `origin/master` d2aa4ad). Nothing pushed.
Facts these plans rest on (checked in the repo, 2026-12-11):

- Build: `Makefile` → `src/Makefile` (g++, C++14, `CONFIG.mine`, links `ssl crypto mpirxx mpir cryptopp mysqlcppconn`). A second, stale `src/CMakeLists.txt` (C++11, `MAX_GFP_SZ=2` vs `3` in `CONFIG`).
- x86-only: `src/Makefile` ARCH `-mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2`; intrinsics in 15 files (`src/Tools/{aes-ni,MMO,random,CBC-MAC,aes,avx_memcpy}`, `src/Math/gf2n*`, `src/GC/Garbled.h`, `src/OT/BitVector.h`, `src/OT/BitMatrix*`).
- Compiler (MAMBA) is Python 2 (`compile-mamba.py`, `Compiler/`); new assembler `scasm` is Rust, pinned `nightly-2021-01-15` (`rust-toolchain`), workspace `Cargo.toml`.
- Deps installed by `installation/setup-project.sh` (duplicate of `install-dependencies.sh`): apt + MPIR 3.0.0, OpenSSL 1.1.1g, Crypto++ 8.2.0, Catch2 v2 (built into `/opt` with sudo), cereal, `curl | sh` rustup, appends to `~/.bashrc`.
- `docker-compose.yml` today only starts a MySQL server (`mysql` image, unpinned).
- `compile.sh` rebuilds the whole C++ runtime after every MAMBA compile and edits `src/config.h` with `sed`.
- Test modes are compile-time macros in `src/config.h` (`return_triple_zero`, `return_dabit_zero`, `ignore_share_db_count`, …): a build with them on returns zero shares.
- Tests: `run_unit_tests.sh` (Catch2 `Test/*.x`), `run_tests.sh` (copies `Auto-Test-Data/<n>` into `Data/`, runs `Scripts/test*.sh`, 2–10 players on localhost). Test certs in `Auto-Test-Data/Cert-Store`.
- `pytorch-implementations/`: 60,040 files, 352 MB, 60,008 PNGs (datasets) committed to git (`.git` is 236 MB).
- Dealer is not in this repo; the converter is in `Crypto-TII/FANNG-MPC-Converter`. Here: `src/Converter` (matrix-triple storage), `src/DatabaseControllers/MySQL_Controller`, `src/Input_Output`.

---

## Plan 1: Docker

Goal: build and run FANNG-MPC (compile a MAMBA program, run N players, optional MySQL) with `docker compose`, no host install.

| # | Change | Files |
|---|---|---|
| D1 | Multi-stage `Dockerfile`: `deps` stage (Ubuntu 22.04, apt deps, MPIR 3.0.0 / OpenSSL 1.1.1g / Crypto++ 8.2.0 / Catch2 v2.13.10 built from source with checksum checks, Python 2.7 + numpy, Rust via pinned `rust-toolchain`), `build` stage (`make progs`, `cargo build` of `scasm`), `runtime` stage (binaries, Compiler, Programs, non-root user). | `Dockerfile`, `.dockerignore` |
| D2 | `CONFIG.mine` generated in the image (ROOT=/opt/fanng, OSSL=/opt/openssl). `-mtune=native` dropped from the image build (portable binary); ISA flags kept. | `Dockerfile` |
| D3 | `docker-compose.yml`: keep MySQL (pin tag `mysql:8.0.x`), add `player0..N-1` services from one image on a private network; `Cert-Store` and `Data` as volumes; test certs only from `Auto-Test-Data` (labelled test-only). Profiles: `fs` (no DB) and `db`. | `docker-compose.yml`, `docker/` scripts |
| D4 | Entry script: `compile <program>`, `player <id> <program>`, `test-unit`, `test-set <n>`. | `docker/entrypoint.sh` |
| D5 | Tests (on maia only): unit tests + `run_tests.sh` sets 1–3 in the container; a 2-player full-threshold run of one program across two containers; MySQL profile with `Scripts/test_DB.sh`. Each run in the background with a hard time limit. | — |
| D6 | maia hygiene: record `docker ps -a/images/volumes/networks` + a dedicated buildx builder; everything named `fanng-claude-*`; at the end `compose down -v`, remove images, remove the builder (its cache goes with it), remove `~/fanng-claude-tmp`; diff the before/after records. | — |

Platform: `linux/amd64` only (x86 intrinsics). Apple Silicon runs it emulated (see Plan 4).

## Plan 2: Code clean-up ("optimize the code base")

Principle: no behaviour change in the MPC protocols; every step proved by the same tests green before and after, and identical program outputs on the test sets. No file deleted without agreement.

| # | Change | Why |
|---|---|---|
| O1 | One build system: keep `src/Makefile` (used by every script); fix or remove the stale `src/CMakeLists.txt` (a decision). | Two disagreeing builds (C++11 vs 14, MAX_GFP 2 vs 3). |
| O2 | `compile.sh`: stop rebuilding the C++ runtime and stop `sed`-editing `src/config.h` per program compile; the `-F` memory flag becomes a build option. | A program compile should not change the runtime. |
| O3 | Test-mode macros (`return_*_zero`, `ignore_*_db_count`): one `FANNG_TEST_MODE` switch; a startup banner and a refusal to start with real certs when on. | A build with test mode on is silently insecure. |
| O4 | One install script (merge `install-dependencies.sh` and `setup-project.sh`), no `~/.bashrc` append, no `curl | sh`; Docker is the documented path. | Duplicated, edits the user's shell. |
| O5 | `Scripts/`: one parameterised test runner for `test`, `test_32`, `test-n-10` and the wasm variants. | 9 near-copies. |
| O6 | Isolate x86 intrinsics behind one header (`src/Tools/simd.h`); prerequisite for macOS native. | 15 files include intrinsics directly. |
| O7 | `pytorch-implementations/` datasets (352 MB PNGs) out of the tree, replaced by a download script (a decision; history rewrite not proposed). | Repo weight. |
| O8 | `.gitignore` for build outputs (`*.o`, `*.x`, `*.a`, `target/`, `Programs/*/*.bc|.sch|.asm`, `Scripts/logs`). | Generic template today. |

Out of scope unless decided otherwise: Python 2 → 3 port of MAMBA, Rust toolchain upgrade, protocol changes, the converter repo.

## Plan 3: Architecture page (diagram-design)

`architecture/index.html` (single self-contained file, light default) with:

1. What FANNG does: client + model owner + dealers (paper Fig. 1), one line on the threat model (dishonest majority, active security with abort).
2. System design: the five components (Dealer, Converter, Pre-processing unit, Storage, Evaluation engine) as an architecture diagram, offline vs online.
3. Pipeline: MAMBA (Python) → scasm (Rust) → bytecode → SCALE runtime (C++): a layer stack mapping to folders.
4. Pre-processed material: the new instructions (OGC/LOADGC/EGC, OTRIPLE/LOADTRIPLE, LOADCT/CT_DYN, ODABIT/LOADDABIT, OSRAND/LOADSRAND/SRAND, SUMS/SUMC) as a table, with the store → load → consume flow.
5. ReLU + n truncations (trunc_ltz) as a short flow.
6. Results from the paper (Tables 2–6) as small tables, cited.
7. Code map from graphify: god nodes, largest communities by folder, the link to `architecture/graphify/graph.html` and `GRAPH_REPORT.md`.
8. Known limits (from the paper and the code): sequential GC evaluation in activations, dealer only does matrix triples, x86 only, Python 2.

Plus `architecture/graphify/` (graph.html, GRAPH_REPORT.md, graph.json) and `papers/2023-1918-4.pdf`.

## Plan 4: macOS

Two levels; one is chosen.

- M-a (Docker on macOS): the Plan 1 image on Docker Desktop. Apple Silicon runs `linux/amd64` under Rosetta/QEMU; AVX/BMI2/ADX may not be emulated → check, and if not, a build variant without `-mavx -mbmi2 -madx`.
- M-b (native macOS, arm64): replace the x86 intrinsics behind O6 with NEON/ARMv8 crypto (AES, PMULL) or a portable fallback, Homebrew deps (GMP instead of MPIR, openssl@1.1/3, cryptopp, mysql-connector-c++), clang flags. Large; can be tested only on a Mac, not on maia.
