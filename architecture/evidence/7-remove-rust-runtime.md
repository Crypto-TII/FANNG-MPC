# #7 evidence: the Rust runtime path is removed

- The workspace drops `src` (package `scale-binaries`, the Rust `player`/`setup` front end over the C++ runtime); `src/Cargo.toml`, `src/build.rs` and `src/src/` are removed with `git rm`.
- `Player.x` / `Setup.x` lose the `USE_RUST=1` branch. They still run `set -ex` and then the C++ binary, as before.
- Kept: `scasm` (Assembler), the wasm pipeline (`compile-rust.sh`, `WebAssembly/`), and the C++ files. Their `#ifndef USE_RUST` guards are harmless without the crate.

## Cargo.lock, regenerated offline in the #7 image (`cargo metadata --offline`)

```
lines: 935 -> 910
removed: glob 0.3.0, pkg-config 0.3.19, scale-binaries 0.0.1
added or changed: none (diff has no added lines: 0)
```

`cargo build --release --locked --bin scasm --bin scale_repo_helper` and the same baseline: see the #7 verification run.
