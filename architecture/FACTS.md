# FANNG-MPC: fact sheet for the architecture page (#7)

Every claim about the paper and the design on `architecture/index.html` comes from this list. Each fact has its source:
- **[P §x]**: the paper, ePrint 2023/1918, in `papers/2023-1918-4.pdf`;
- **file, or file and name**: the code planned as 0.5.0. No line numbers: they move with every change.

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
| F5 | Dealer module | Makes Beaver, matrix and convolution triples with BGV FHE (4-level BGV; Chen et al. matrix triples, Mono–Güneysu matrix multiplication, TopGear ZKPoK). | The BGV dealer module is not in this repo. `Programs/matrix_triples_generation` makes matrix triples for LeNet from FANNG's own offline phase; `Scripts/demo-lenet.sh` uses it. Paper parameters: log q ≈ 760, λ = 128 [P §3.1.2]. |
| F6 | Converter | Re-shares the dealers' SPDZ values (x, MAC(x), Δ) into 2-party shares for client and model owner, using a PRF to cut communication. | `Crypto-TII/FANNG-MPC-Converter` (README.md, "Conversion of Preprocessed Materials in the Dealer Model"). In this repo, `src/Converter/` reads, writes and deletes rows of the `share` table (`Converter_Storage::read_then_delete`). [P §3.2] |
| F7 | Preprocessing unit | Makes garbled circuits offline, truncation masks, daBits, authenticated singles. The page calls it the offline run (F29). | `src/Offline/`, `src/OT/`; by instruction: `Compiler/offline_gc_lib.py`, `bounded_randomness_lib.py`, `dabit_lib.py` [P §3.3] |
| F8 | Storage support | Controller-based I/O: files or MySQL (8.4 in `docker-compose.yml`), chosen in a per-player config file, no recompilation. Matrix triples, and Beaver triples, daBits and bounded randomness stored by a program, need MySQL (`src/Processor/Processor.h`, `MD-Files/storage-config-file.md`). | `src/Tools/Storage_Config.*`, `src/DatabaseControllers/MySQL_Controller.*`, `Auto-Test-Data/1/StorageConfig-P0.txt` (`Storage_type=FileSystem`), `database/*.sql` [P §3.4] |
| F9 | Evaluation engine | Runs the online phase with the ML and generic libraries. | `src/Processor/`, `Compiler/*_lib.py` [P §3.5] |

## Pipeline (code)

- **F10.** Program (Python, MAMBA) → `compile-mamba.py` (Python 2) → assembly → `scasm` (Rust, `Assembler/`, toolchain `nightly-2021-01-15`) → bytecode `.bc` / schedule `.sch` → `Player.x` (C++ SCALE runtime, `src/`). Driven by `compile.sh` → `compile-new.sh`.
- **F11.** `compile.sh` runs `make progs` after each program compile: it rebuilds only the runtime files whose source, headers (`src/config.h` included) or compiler flags changed.
- **F12.** Runtime folders: `src/Processor` (bytecode VM), `src/LSSS` (secret sharing), `src/Offline` (triples, sacrifice), `src/OT`, `src/GC` (garbled circuits), `src/FHE` (BGV for SPDZ offline), `src/Mod2Engine`, `src/System` (networking, TLS), `src/Input_Output`, `src/DatabaseControllers`, `src/Converter`.

## New instructions for preprocessed material [P §3.3.1, §3.6, §3.7]

Opcode from `Compiler/instructions_base.py`, runtime case in `src/Processor/Instruction.cpp`.

| Material | Make and store | Load | Use |
|---|---|---|---|
| Garbled circuits | `OGC` 0xDF | `LOADGC` 0xE9 | `EGC` 0xE8 |
| Beaver triples | `OTRIPLE` 0x54 | `LOADTRIPLE` 0x55 | `TRIPLE` |
| Matrix / convolution triples | dealers (F5), or `Programs/matrix_triples_generation` for LeNet; then the converter | `LOADCT` 0xEA | `CT_DYN` 0xEC, `CTRIPLE` 0xEB |
| daBits | `ODABIT` 0x56 | `LOADDABIT` 0x57 | `DABIT` 0x53 |
| Bounded random masks | `OSRAND` 0xED | `LOADSRAND` 0xEE | `SRAND` 0xEF |
| DPF items and masks (not in the paper) | `Player.x -mode offline -dpfs`, `-dpf-masks` | `Player.x -mode online` | `MASKDPF` 0x58, `EVALDPF` 0x59 (`Compiler/dpf_lib.py`) |
| Sums | — | — | `SUMS` 0x2D, `SUMC` 0x2E |

- **F13.** Library wrappers:
  - `Compiler/triple_lib.py` (`store_triples_to_db`, `load_triples_from_db`, `get_next_triple`, …). The paper calls it `triples_lib.py`.
  - `matrix_triple_lib.py`, `dabit_lib.py`, `bounded_randomness_lib.py`, `offline_gc_lib.py`.
- **F14.** When too little preprocessed material is in memory, `TRIPLE`, `DABIT` and `SRAND` fall back to the online factory [P §3.6] (`src/Processor/Processor.h`: `obtain_beaver_triples`, `write_daBit`, `obtain_bounded_randomness`). `EGC` stops with `No_available_circuits_to_evaluate_exception` (`Processor.cpp`, `evaluate_garbled_circuit`); `CT_DYN` and `CTRIPLE` stop too (`Processor.h`: `obtain_matrix_triple_by_triple_id`, `obtain_next_matrix_triple`). In a test build they return zeros or make one circuit and reuse it.

## Private comparison and ReLU [P §3.5]

- **F15.** `rabbit_sint(x, y, mode)` (`Compiler/rabbit_lib.py`). Modes (same file): RABBIT_SLACK, RABBIT_LIST, RABBIT_FP, RABBIT_CONV, RABBIT_LESS_THAN, DABITS_LTZ (default), DABITS_TRUNC_LTZ.
- **F16.** ReLU with n truncations in one pass (trunc_ltz): the comparison and the probabilistic truncation share one mask, so batched truncations run alongside the comparison. Used by `relu_trunc*` (`Compiler/relu_lib.py`).
- **F17.** 64-bit word limit from the GC processor: mantissa + n·d ≤ k = 64. [P §3.5.2]
- **F18.** Instructions per ReLU, from paper Table 5:

  | Version | Instructions |
  |---|---|
  | Baseline | about 2.6 million |
  | trunc_ltz | about 480 thousand |
  | Vectorised trunc_ltz | about 76 thousand |

## ML and other libraries

- **F19.** `matrix_lib.py` (fully connected, convolution), `folding_lib.py` (pooling), `relu_lib.py`, `relu_parallel_lib.py`, `af_lib.py`; graph library `mpc_graph_lib.py`. [P §3.5.3, §3.7]
- **F20.** Configurable number of TLS connections to open more than about 100 thousand elements per round: `maximum_number_of_ssl_connections 10` (`src/config.h`). [P §3.7]

## Results (summary, cited; tables not copied) [P §4, Tab. 6]

- **F21.** 2-party full threshold:

  | Model | Local or ping network | WAN |
  |---|---|---|
  | LeNet (MNIST) | seconds (10 s local, 20 s ping) | about 7 minutes (410 s) |
  | VGG16 (CIFAR-10) | about 9–19 minutes | about 5 hours |

- **F22.** Activations dominate the cost. Without them, VGG16 takes about 8 minutes on every network. The cause is garbled-circuit evaluation running one after another; the paper names parallel evaluation as future work.

## Paper vs code as committed (verified 2027-01-02)

- **F23.** `src/config.h` has every test switch set to 1:
  - `reuse_circuit_zero`;
  - `ignore_share_db_count`, `ignore_dabit_db_count`, `ignore_triple_db_count`;
  - `return_share_zero`, `return_triple_zero`, `return_dabit_zero`, `return_dpf_zero`.

  Builds from master return zero triples, daBits and shares, and reuse a garbled circuit (`src/Processor/Processor.cpp`, `evaluate_garbled_circuit`). They are test builds, not secure ones. Each switch can be set with `-D` in `EXTRA_FLAGS` (`src/Makefile`).
- **F24.** In the paper, dealers make matrix triples only; the other material is made by the MPC servers. [P §5]
- **F25.** x86-64 only:
  - flags `-maes -mpclmul -msse4.1 -mavx -mbmi2` (`src/Makefile`, `Test/Makefile`);
  - intrinsics and inline assembly in `src/Tools`, `src/Math`, `src/OT`, `src/GC`.
- **F26.** Compiler in Python 2. The image is Ubuntu 20.04 with OpenSSL 3.5.10 and GMP 6.3.0 (`Dockerfile`).
- **F27.** Test cases C1 to C11: `docker/run-case.sh`, `MD-Files/test-cases-and-converter.md`. The demo: `Scripts/demo.sh`, service `demo` in `docker-compose.yml`; with the converter: `Scripts/demo-converter.sh`, service `demo-converter`.

## Offline and online runs (not in the paper)

- **F29.** `Player.x -mode all|offline|online` (`src/Player.cpp`, `enum class Run_Mode` in `src/Offline/Material_Run.h`).
- **F30.** Threads, all started in `Run_Scale` and given their work in `Main_Func` (`src/System/RunTime.cpp`):
  - numbers 0 to 5T-1 for T online threads: per online thread one each for triples, squares, bits and input masks, and the online thread itself. An online run starts only the last kind. An offline run starts the first four, and the fifth, which then makes daBits, shared bits, AND triples and circuits, only if the options ask for them;
  - from 10000: FHE factories, full threshold only (`-f`, default 2), not in an online run;
  - 20000 and 20001: aBit and aAND threads (sets with OT), or 20000 alone for the mod-2 engine. Not with `-dOT`, not in an online run, and in an offline run only if asked for.
- **F31.** Players compare their settings first: `Material_Run::prepare` and `start`. A block is erased before use, and a batch or key whose run did not end cleanly is refused: `MD-Files/offline-online-design.md`, section 3.
- **F32.** The usage report at the end of a run: `src/Offline/Material_Use.cpp`.
- **F33.** The design still needs a line-by-line review by a second person: `MD-Files/offline-online-design.md`.

## Code map (graphify, 515 source files, AST only)

- **F28.**
  - Size: 9,498 nodes, 22,353 edges, 327 communities. Cohesion is low (about 0.01–0.07), so the clusters follow files more than modules.
  - Most connected: `Share`, `sint`, `Compiler`, `bigint`, `Processor`, `gfp`, `gf2n`, `cint`, `regint`, `vectorize()`.
  - Cycles in `Assembler/src`: `compiler.rs` ↔ `errors.rs` ↔ `span.rs`.

  Source: `architecture/graphify/GRAPH_REPORT.md`. The table of folders on the page was written by hand from the tree.
