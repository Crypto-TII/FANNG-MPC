# #7 evidence: test switches can be set from the build

```
$ g++ -E -dM -x c++ config.h  (before vs after, sorted)
identical: 2358 macros

$ g++ -E -dM -x c++ -Dreturn_share_zero=0 -Dignore_share_db_count=0 src/config.h | grep ...
#define ignore_share_db_count 0
#define return_share_zero 0
#define return_triple_zero 1
#define reuse_circuit_zero 1

$ bash -n Scripts/test_DB.sh && grep -c config.h Scripts/test_DB.sh
1
```

- The 7 test switches (`reuse_circuit_zero`, `ignore_{share,dabit,triple}_db_count`, `return_{share,triple,dabit}_zero`) are wrapped in `#ifndef`. Defaults unchanged.
- `src/Makefile` adds `$(EXTRA_FLAGS)` at the end of `CFLAGS`; `make` reads it from the environment, so `compile.sh` is unchanged.
- `Scripts/test_DB.sh` no longer edits `src/config.h` (the remaining match is a comment). Its `StorageConfig` edits stay: they change data files, not code.
- Not touched: `ignore_memory_sizes` and `REG_MAX*`, which `compile-mamba.py -F` rewrites (plan step 7, later).

Run checks (same baseline; test_DB under MySQL): see the #7 verification run and #8.
