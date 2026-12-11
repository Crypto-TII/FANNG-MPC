# Changelog (development)

One line per sub-issue, grouped by parent issue. Each parent issue links its pull request into `develop` (merge commit, so the sub-issue commits stay); each release links its tag on `master` (squashed). Users read [CHANGES.md](../../CHANGES.md) instead.

Status: PR "to open" means the branch is ready locally and waits to be pushed.

## #11 Bug fixes — branch `hotfix/11-compiler-and-unit-tests` from `master`, PR → `master`: to open · release v0.2.1: to tag
- `fix` P1: `or_op`, `mul_op`, `xor_op` take the third argument `PreOpL` passes (regression of v0.2.0); `test_vector` uses `get_triples_vectorized`; the result checker stubs `Compiler.triple_lib`.
- `fix` P2: `Test-Serialization`, `Test-GC_Storage` and `Test-Choicebits` compile again (test files only).

## #7 Architecture, Docker, clean-up, macOS — one PR → `develop`: to open
- Clean-up (build flags reach the compiler, `cargo --locked`, one install script, datasets downloaded with checksums).
- Architecture page.
- Docker (image, MySQL profile, two-party profile, README section).
- #7 macOS: #9 (guide; the run on a Mac is pending).

## #14 Project rules — branch `feature/14-project-rules`, PR → `develop`: to open
- `chore` P1: `develop` branch, commit convention, `CLAUDE.md` and `.claude/agents` (docs-qa, skeptic), agent material moved to `architecture/claude/`, this changelog and `CHANGES.md`, the development flow on the architecture page; `killall` → `pkill`; two unused files removed.
- `chore` P2: GitHub labels, parent issues with sub-issues.

<!-- Link forms: PR https://github.com/Crypto-TII/FANNG-MPC/pull/<n> · tag https://github.com/Crypto-TII/FANNG-MPC/releases/tag/<tag> -->
