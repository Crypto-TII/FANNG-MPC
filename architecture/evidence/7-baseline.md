# #7 evidence: baseline on maia (test set 1, file-system storage)

Image `fanng-claude:testmode` (test mode on). One container, `--network none`, 3 players on 127.0.0.1. Runner: [scripts/baseline.sh](scripts/baseline.sh). It calls the unmodified `Scripts/test.sh` once per program, with the same list and options, so one failure does not stop the rest.

## Raw result

```
fanng: TEST MODE: zero triples/daBits/shares and reused garbled circuits (src/config.h). Not secure; never use with real data.
RESULT Test-Serialization NOT-BUILT
RESULT Test-Choicebits NOT-BUILT
RESULT Test-GC_Storage NOT-BUILT
RESULT test_array PASS 33s
RESULT test_branch PASS 34s
RESULT test_branching FAIL rc=1 0s
RESULT test_comparison PASS 36s
RESULT test_count FAIL rc=1 44s
RESULT test_empty_tape PASS 33s
RESULT test_flex PASS 34s
RESULT test_float FAIL rc=1 0s
RESULT test_floatingpoint FAIL rc=1 0s
RESULT test_float_sorting PASS 47s
RESULT test_float_vector FAIL rc=1 1s
RESULT test_for_range_multithread PASS 39s
RESULT test_function PASS 33s
RESULT test_idle_threads PASS 37s
RESULT test_lib PASS 33s
RESULT test_loop PASS 33s
RESULT test_map_reduce PASS 38s
RESULT test_mem_order PASS 34s
RESULT test_new_threads PASS 46s
RESULT test_threads PASS 36s
RESULT test_vector FAIL rc=1 0s
RESULT test_sfix FAIL rc=1 0s
RESULT test_sqrt FAIL rc=1 0s
RESULT test_custom_array PASS 37s
RESULT test_fix_array PASS 36s
RESULT test_all FAIL rc=1 0s
RESULT test_sbit PASS 36s
RESULT test_stacks PASS 35s
RESULT test_sregint PASS 40s
RESULT test_matrix_equality PASS 39s
RESULT test_math FAIL rc=1 0s
RESULT test_folding_lib FAIL rc=1 1s
RESULT test_sigmoid FAIL rc=1 0s
RESULT test_convolution PASS 41s
RESULT test_convolution_sfix PASS 266s
RESULT test_fc_layer PASS 35s
RESULT test_fc_layer_sfix PASS 46s
RESULT test_random_gc PASS 48s
RESULT test_relu PASS 287s
RESULT test_relu_parallel PASS 79s
RESULT test_rabbit PASS 56s
RESULT test_parallel_trunc PASS 68s
RESULT test_workaround_open_huge_vectors PASS 38s
BASELINE-DONE
```

**31 pass, 12 fail, 3 unit tests not built** (43 programs). Bytecode checksums of the passing programs: [7-baseline-bytecode.sha256](7-baseline-bytecode.sha256) (139 files); #7 must reproduce them byte for byte.

## Why they fail (all in the repo on master, not in Docker)

| Failure | Programs | Cause |
|---|---|---|
| `TypeError: or_op() takes exactly 2 arguments (3 given)` | 10: test_all, test_branching, test_float, test_float_vector, test_floatingpoint, test_folding_lib, test_math, test_sfix, test_sigmoid, test_sqrt | `Compiler/AdvInteger.py:194` `PreOpL` calls `op(a, b, j != 0)`; `or_op(a, b)` at line 39 takes two. |
| `ValueError: too many values to unpack` | test_vector | `Programs/test_vector/test_vector.mpc:104` unpacks 3 values from `get_next_triple(16)`, which returns one vector of size 48 (`Compiler/triple_lib.py:23`). |
| `NameError: global name 'program' is not defined` | test_count | `get_next_triple` (`Compiler/triple_lib.py:22`) builds `sint()` in a module that never imports `program`. |
| Not built | Test-Serialization, Test-Choicebits, Test-GC_Storage | See [#7](7-docker-image.md): `Test-Serialization.cpp` no longer compiles and `make test` errors are ignored. |

These are compiler changes, so they are fixed separately (#11), not part of this sub-issue. Timing: about 33 s per program, nearly all of it `compile.sh` rebuilding the C++ runtime (`make clean; make progs`).
