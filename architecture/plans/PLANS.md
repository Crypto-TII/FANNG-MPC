# FANNG-MPC: agreed plans (author + skeptic review)

Draft: `PLANS-draft.md`. The skeptic (MPC systems engineer, MP-SPDZ background) reviewed it against the code. The findings below were re-checked in the source. Items marked **[decision]** needed a decision before they started.

## Facts that changed the plans (verified)

- `src/config.h:181–208`: all test switches are **on** in master: `reuse_circuit_zero 1`, `ignore_*_db_count 1`, `return_share_zero 1`, `return_triple_zero 1`, `return_dabit_zero 1`. With zero triples, opening x−a reveals x. `src/Processor/Processor.cpp:871–882` reuses garbled circuit 0 and never erases it. Any build from master is a **test build, not a secure one**.
- `compile.sh:22–23` runs `make clean; make progs` after every program compile. `-F` writes per-program register sizes into `src/config.h`, so the runtime binary depends on the program.
- `Scripts/run-common.sh:20`: `kill -9` on every process matching "player" (case-insensitive) on the host. Run it only inside containers.
- x86 lock-in goes beyond the intrinsics: inline asm in `src/Math/mpn_routines.h` and `src/Math/Zp_Data.h`, `cpuid` in `src/Tools/cpu-support.h`, `-march=native` in `src/build.rs:47`, the ISA flags in `Test/Makefile:8`. Without AES-NI, `src/Tools/random.cpp` silently falls back to table AES, which is not constant-time.
- `docker-compose.yml` publishes MySQL on every host interface.
- There are three build paths: `src/Makefile`, the stale `src/CMakeLists.txt`, and the Cargo crate `src` (`USE_RUST=1`).
- `run_tests.sh` always runs sets 1–27, each with a full C++ rebuild. `Test-GC_Storage` needs MySQL. No test set uses a MySQL `StorageConfig`.
- `malloc.h` (`src/System/Networking.cpp:11`, `Player.cpp:11`), bash-4 arrays (`compile.sh:16`) and GNU `sed -i` all block macOS natively.

## Plan 1: Docker (first)

1. **maia, read-only:** record CPU flags (avx, bmi2, adx, aes, pclmulqdq), Docker version, and the `ps -a`, `images`, `volumes`, `networks` lists. Everything created is named `fanng-claude-*` and built on a dedicated buildx builder. No published ports. Every run in the background with `timeout`.
2. **`Dockerfile`, one image, Ubuntu 20.04** (parity with the README). MPIR 3.0.0, OpenSSL 1.1.1g, Crypto++ 8.2.0 and Catch2 v2.13.10, each checked by checksum. Python 2.7 with numpy 1.16.6. Rust from `rust-toolchain`. `make progs` and `cargo build --locked -p scasm` only. Source copied in (no bind mount). `.dockerignore` excludes datasets, `.git` and build outputs. The image tag ends in `-testmode` and the entrypoint prints a test-mode banner while the `config.h` defaults are the test ones, and checks the CPU flags in `/proc/cpuinfo` (avx, bmi2, adx, aes, pclmulqdq) before it starts.
3. **Baseline on unmodified master, in the container:** set 1 (`test_all`) and the FileSystem unit tests. Record what passes and what fails **today**. Later steps are judged against this record.
4. **Then:**
   - a MySQL profile: pinned 8.4 LTS by digest, internal network only, a written `StorageConfig`, `Test-GC_Storage` and `test_DB.sh`;
   - a two-container 2-party run, with one `NetworkData.txt` generated per run (Docker service names resolve; TLS checks the certificate CN);
   - test certificates come only from `Auto-Test-Data` and are labelled test-only.
5. **Cleanup on maia:** `compose down -v`, remove the images and the builder made for this work (its cache goes with it), remove `~/fanng-claude-tmp`, then compare against the record from step 1, `docker buildx ls` included.

## Plan 2: Clean-up (after the baseline)

Rule: no protocol change. Each step is proved before and after, three ways:
- the same baseline results;
- byte-identical `.bc`/`.sch` files for compiler and script changes;
- identical `Scripts/logs` outputs from a `-DDETERMINISTIC` debug build for C++ refactors (never shipped).

1. `config.h` macros become `#ifndef X / #define X <same default>`; the tests pass `-D…` instead of editing with `sed`. Proof: identical preprocessed output. Defaults unchanged until **[decision]** decide (Q1).
2. A `.gitignore` for build outputs (`*.o`, `*.x`, `*.a`, `target/`, `Programs/*/*.bc|.sch|.asm`, `Scripts/logs`); `Assembler/tests/*.asm` stays tracked.
3. `ARCH` can be overridden in `CONFIG.mine` (as in MP-SPDZ); `build.rs` and `Test/Makefile` read the same flags.
4. `run_tests.sh` takes a set range; the scripts' host-wide `kill -9` is limited to our own processes.
5. One install script (`install-dependencies.sh` and `setup-project.sh` merged), with no `~/.bashrc` append; the Dockerfile becomes the documented path.
6. **[decision]** Delete `src/CMakeLists.txt` and the Cargo `src` crate? Move the `pytorch-implementations` datasets out (a download script; history unchanged)?
7. Later, as a separate decision: drop `compile.sh`'s rebuild-per-compile once `-F` is a build argument.

Out of scope: protocol changes, the converter repo, and the Python 2 → 3 port unless decided otherwise (Q4).

## Plan 3: Architecture page

`architecture/index.html` (diagram-design, self-contained, light):

1. What FANNG does: client, model owner, dealers (one of many dealers trusted).
2. Settings, as in the paper: full threshold (dishonest majority, active security with abort) and Shamir/replicated (honest majority).
3. System design: dealer, converter, preprocessing unit, storage, evaluation engine; offline vs online.
4. Pipeline: MAMBA (Python 2) → scasm (Rust) → bytecode → SCALE runtime (C++), mapped to folders.
5. Preprocessed material: store → load → consume, with every instruction checked against `Compiler/instructions.py` (CTRIPLE included).
6. ReLU with batched truncation (trunc_ltz).
7. **Paper vs code as committed:** test-mode defaults, garbled-circuit reuse, the dealer not in this repo, x86 only, Python 2.
8. Results: summarised and cited with a link to the paper, no copied tables.
9. Appendix: the graphify outcome (three facts and links to `graphify/graph.html` and `GRAPH_REPORT.md`).

`papers/2023-1918-4.pdf` stays; ePrint licence to confirm (one of its authors maintains this repo).

## Plan 4: macOS (last)

- **M-a, Docker Desktop:** written up; run once on a Mac, because maia cannot run Docker Desktop. Emulated amd64 (Rosetta or QEMU) may lack AVX, BMI2 or ADX; a missing one means SIGILL anywhere, because `-mbmi2` lets the compiler emit those instructions in any function. If it does, a build variant without `-mavx -mbmi2 -madx`. Timings under emulation do not count.
- **M-b, native arm64:**
  - SIMDe (MIT) behind one `intrinsics.h`;
  - ARMv8 AES and PMULL, so there is no fallback to table AES;
  - GMP instead of MPIR;
  - a `malloc.h` fix;
  - portable scripts.

  Known-answer vectors are generated on x86 first (gf2n, AES, Zp). Needs Python 3 or a Python 2 build; a separate decision.

## Open questions [decision]

1. **Test-mode defaults:** keep them (the image is labelled test-mode) or switch to secure defaults? Switching changes test behaviour.
2. **Base image:** Ubuntu 20.04 with OpenSSL 1.1.1g for parity first, then 22.04/24.04 with OpenSSL 3 as a second step?
3. **macOS:** M-a only, or M-b too? M-b is tested on a Mac, not on maia.
4. **Python 2 → 3 port:** in scope? It blocks native macOS.
5. **Deletions:** delete `src/CMakeLists.txt` and the Cargo `src` crate, and moving the datasets out?
6. **Page style (diagram-design):** default editorial skin, or the TII branding?

## Decisions (2026-12-11)

1. Test-mode defaults kept; image tagged `-testmode` with a banner. Secure defaults are a later, separate change.
2. Base image Ubuntu 20.04 + OpenSSL 1.1.1g first; 22.04/24.04 + OpenSSL 3 as a second step against the baseline.
3. macOS: M-a only (Docker on Mac, run once on a Mac). No native port, so Python 2 → 3 stays out of scope.
4. Deletions: `src/CMakeLists.txt`, the Cargo `src` crate (USE_RUST path), and moving the `pytorch-implementations` datasets out behind a download script. Each is still proved against the baseline.

## Further decisions (2026-12-11)

1. #10: remove only what this work made on maia (fanng-claude images, builder and its volume, its containers and networks, `~/fanng-claude-tmp` with `rm -r`), then compare with the #7 snapshot.
2. #8: pull `mysql:8.4` on maia, internal network, no published port; removed in #10.
3. Fast-forward `feature/7-docker-architecture-cleanup-macos` to each parent issue branch once its checks pass, before the review. Local only.
4. #7: the datasets are public (MNIST, CIFAR-10), so the download script fetches them from their official sources with pinned checksums; no hosting choice is needed.
