# #7 evidence: one place for the CPU flags

`make -n -B` (every compile command), run locally with `CONFIG.mine` copied from `CONFIG`:

```
src: old be9908ae8a79 new be9908ae8a79 IDENTICAL
Test: old 12c96327c84a new 12c96327c84a IDENTICAL
src  old:  120 -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
src  new:  120 -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
src  env ARCH=x86_64 (ignored):  120 -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
src  make ARCH=-march=armv8-a: 120 commands use it
Test  old:   28 -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
Test  new:   28 -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
Test  env ARCH=x86_64 (ignored):   28 -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
Test  make ARCH=-march=armv8-a: 28 commands use it
src  ARCH = -march=x86-64-v3 in CONFIG.mine: 120 commands use it, 0 still carry -mbmi2
```

- `src/Makefile` and `Test/Makefile` keep their flags as the default, used only when `ARCH` is not set in a makefile (`$(origin ARCH)` is not `file`). An `ARCH` from the environment is ignored on purpose: some systems export `ARCH=x86_64`, which would drop AES-NI and AVX.
- `CONFIG` documents the setting (commented out), so existing `CONFIG.mine` files keep working unchanged.
- Not changed: `KeyGen/Makefile` has its own, different flags (no BMI2/ADX, with `-g`); merging them would change that build. `src/build.rs` (`-march=native`) leaves with the Rust crate in #7.
