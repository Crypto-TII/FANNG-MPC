# FANNG-MPC: fact sheet for the architecture page (#7)

Every claim about the paper and the design on `architecture/index.html` comes from this list. Each fact has its source:
- **[P §x]**: the paper, ePrint 2023/1918, in `papers/2023-1918-4.pdf`;
- **file:line**: the code on branch `feature/7-docker-architecture-cleanup-macos`, cut from master d2aa4ad.

## What it is

- **F1.** FANNG-MPC is a fork of SCALE-MAMBA for private neural-network inference ("MLaaS"), and it still runs any MPC program. [P abstract, §1.2]
- **F2.** It keeps SCALE-MAMBA's protocols over prime fields F_p and F_2, with active security:
  - full threshold (dishonest majority, security with abort);
  - Shamir, replicated and generic monotone-span-program schemes (honest majority).

  [P §2]
- **F3.** Main use: a client with private data and a model owner with private weights act as the two MPC servers; dealers make preprocessed material. [P §1.2 Fig. 1, §3.2]
- **F4.** A group of untrusted dealers runs an MPC protocol among themselves, so trust drops to one honest dealer out of many, not a single trusted helper. [P §2.1]

## The five components [P §2, Fig. 2]

| | Component | What it does | Where |
|---|---|---|---|
| F5 | Dealer module | Makes Beaver, matrix and convolution triples with BGV FHE (4-level BGV; Chen et al. matrix triples, Mono–Güneysu matrix multiplication, TopGear ZKPoK). | Not in this repo. Paper parameters: log q ≈ 760, λ = 128 [P §3.1.2]. |
| F6 | Converter | Re-shares the dealers' SPDZ values (x, MAC(x), Δ) into 2-party shares for client and model owner, using a PRF to cut communication. | `Crypto-TII/FANNG-MPC-Converter` (README.md, "Conversion of Preprocessed Materials in the Dealer Model"). In this repo, `src/Converter/` holds only matrix-triple storage. [P §3.2] |
| F7 | Preprocessing unit | Makes garbled circuits offline, truncation masks, daBits, authenticated singles. | `Compiler/offline_gc_lib.py`, `bounded_randomness_lib.py`, `dabit_lib.py` [P §3.3] |
| F8 | Storage support | Controller-based I/O: file system or MySQL 8.0, chosen in a per-player config file, no recompilation. | `src/Tools/Storage_Config.*`, `src/DatabaseControllers/MySQL_Controller.*`, `Auto-Test-Data/1/StorageConfig-P0.txt` (`Storage_type=FileSystem`), `database/*.sql` [P §3.4] |
| F9 | Evaluation engine | Runs the online phase with the ML and generic libraries. | `src/Processor/`, `Compiler/*_lib.py` [P §3.5] |

## Pipeline (code)

- **F10.** Program (Python, MAMBA) → `compile-mamba.py` (Python 2, `compile-mamba.py:1`) → assembly → `scasm` (Rust, `Assembler/`, toolchain `nightly-2021-01-15`) → bytecode `.bc` / schedule `.sch` → `Player.x` (C++ SCALE runtime, `src/`). Driven by `compile.sh` → `compile-new.sh`.
- **F11.** `compile.sh` runs `make progs` after each program compile: it rebuilds only the runtime files whose source, headers (`src/config.h` included) or compiler flags changed.
- **F12.** Runtime folders: `src/Processor` (bytecode VM), `src/LSSS` (secret sharing), `src/Offline` (triples, sacrifice), `src/OT`, `src/GC` (garbled circuits), `src/FHE` (BGV for SPDZ offline), `src/Mod2Engine`, `src/System` (networking, TLS), `src/Input_Output`, `src/DatabaseControllers`, `src/Converter`.

## New instructions for preprocessed material [P §3.3.1, §3.6, §3.7]

Opcode from `Compiler/instructions_base.py`, runtime case in `src/Processor/Instruction.cpp`.

| Material | Make and store | Load | Use |
|---|---|---|---|
| Garbled circuits | `OGC` 0xDF (cpp:350) | `LOADGC` 0xE9 (cpp:354) | `EGC` 0xE8 (cpp:346) |
| Beaver triples | `OTRIPLE` 0x54 (cpp:238) | `LOADTRIPLE` 0x55 (cpp:241) | `TRIPLE` |
| Matrix / convolution triples | dealers (F5) | `LOADCT` 0xEA (cpp:409) | `CT_DYN` 0xEC (cpp:417), `CTRIPLE` 0xEB (cpp:413) |
| daBits | `ODABIT` 0x56 (cpp:253) | `LOADDABIT` 0x57 (cpp:256) | `DABIT` 0x53 (cpp:151) |
| Bounded random masks | `OSRAND` 0xED (cpp:245) | `LOADSRAND` 0xEE (cpp:249) | `SRAND` 0xEF (cpp:422) |
| Sums | — | — | `SUMS` 0x2D, `SUMC` 0x2E (cpp:399, 404) |

- **F13.** Library wrappers:
  - `Compiler/triple_lib.py` (`store_triples_to_db`, `load_triples_from_db`, `get_next_triple`, …). The paper calls it `triples_lib.py`.
  - `matrix_triple_lib.py`, `dabit_lib.py`, `bounded_randomness_lib.py`, `offline_gc_lib.py`.
- **F14.** When no preprocessed material is in memory, `TRIPLE`, `SRAND` and `DABIT` fall back to the online factory. [P §3.6] `EGC`, `CT_DYN` and `CTRIPLE` do not: their material must be loaded first (`src/Processor/Processor.h`, `Processor.cpp`).

## Private comparison and ReLU [P §3.5]

- **F15.** `rabbit_sint(x, y, mode)` (`Compiler/rabbit_lib.py:396`). Modes (`rabbit_lib.py:31–34`): RABBIT_SLACK, RABBIT_LIST, RABBIT_FP, RABBIT_CONV, RABBIT_LESS_THAN, DABITS_LTZ (default), DABITS_TRUNC_LTZ.
- **F16.** ReLU with n truncations in one pass (trunc_ltz): the comparison and the probabilistic truncation share one mask, so batched truncations run alongside the comparison. Used by `relu_trunc*` (`Compiler/relu_lib.py:139–200`).
- **F17.** 64-bit word limit from the GC processor: mantissa + n·d ≤ k = 64. [P §3.5.2]
- **F18.** Instructions per ReLU, from paper Table 5:

  | Version | Instructions |
  |---|---|
  | Baseline | about 2.6 million |
  | trunc_ltz | about 480 thousand |
  | Vectorised trunc_ltz | about 76 thousand |

## ML and other libraries

- **F19.** `matrix_lib.py` (fully connected, convolution), `folding_lib.py` (pooling), `relu_lib.py`, `relu_parallel_lib.py`, `af_lib.py`; graph library `mpc_graph_lib.py`. [P §3.5.3, §3.7]
- **F20.** Configurable number of TLS connections to open more than about 100 thousand elements per round: `maximum_number_of_ssl_connections 10` (`src/config.h:169`). [P §3.7]

## Results (summary, cited; tables not copied) [P §4, Tab. 6]

- **F21.** 2-party full threshold:

  | Model | Local or ping network | WAN |
  |---|---|---|
  | LeNet (MNIST) | seconds (10 s local, 20 s ping) | about 7 minutes (410 s) |
  | VGG16 (CIFAR-10) | about 9–19 minutes | about 5 hours |

- **F22.** Activations dominate the cost. Without them, VGG16 takes about 8 minutes on every network. The cause is garbled-circuit evaluation running one after another; the paper names parallel evaluation as future work.

## Paper vs code as committed (verified 2026-12-11)

- **F23.** `src/config.h:176–225` has every test switch set to 1:
  - `reuse_circuit_zero`;
  - `ignore_share_db_count`, `ignore_dabit_db_count`, `ignore_triple_db_count`;
  - `return_share_zero`, `return_triple_zero`, `return_dabit_zero`, `return_dpf_zero`.

  Builds from master return zero triples, daBits and shares, and reuse garbled circuit 0 (`evaluate_garbled_circuit` in `src/Processor/Processor.cpp`). They are test builds, not secure ones.
- **F24.** Dealers make matrix triples only; the other material is made by the MPC servers. [P §5]
- **F25.** x86-64 only:
  - flags `-maes -mpclmul -msse4.1 -mavx -mbmi2` (`src/Makefile:7`, `Test/Makefile:10`);
  - intrinsics and inline assembly in `src/Tools`, `src/Math`, `src/OT`, `src/GC`.
- **F26.** Compiler in Python 2.

## Code map (graphify, 515 source files, AST only)

- **F28.**
  - Size: 9,498 nodes, 22,353 edges, 327 communities. Cohesion is low (about 0.01–0.07), so the clusters follow files more than modules.
  - Most connected: `Share`, `sint`, `Compiler`, `bigint`, `Processor`, `gfp`, `gf2n`, `cint`, `regint`, `vectorize()`.
  - Cycles in `Assembler/src`: `compiler.rs` ↔ `errors.rs` ↔ `span.rs`.

  Source: `architecture/graphify/GRAPH_REPORT.md`.
