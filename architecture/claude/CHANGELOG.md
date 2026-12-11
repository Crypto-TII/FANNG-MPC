# Changelog (development)

One line per sub-issue, grouped by parent issue. Each parent issue links its pull request into `develop` (merge commit, so the sub-issue commits stay); each release links its tag on `master` (squashed). Users read [CHANGES.md](../../CHANGES.md) instead.

Status: PR "to open" means the branch is ready locally and waits to be pushed.

## [#11](https://github.com/Crypto-TII/FANNG-MPC/issues/11) Bug fixes — branch `hotfix/11-compiler-and-unit-tests` from `master`, PR → `master`: to open · release v0.2.1: to tag
- `fix` P1 [#12](https://github.com/Crypto-TII/FANNG-MPC/issues/12): `or_op`, `mul_op`, `xor_op` take the third argument `PreOpL` passes (regression of v0.2.0); `test_vector` uses `get_triples_vectorized`; the result checker stubs `Compiler.triple_lib`.
- `fix` P2 [#13](https://github.com/Crypto-TII/FANNG-MPC/issues/13): `Test-Serialization`, `Test-GC_Storage` and `Test-Choicebits` compile again (test files only).

## [#7](https://github.com/Crypto-TII/FANNG-MPC/issues/7) Architecture, Docker, clean-up, macOS — one PR → `develop`: to open
- Clean-up (build flags reach the compiler, `cargo --locked`, one install script, datasets downloaded with checksums).
- Architecture page.
- Docker (image, MySQL profile, two-party profile, README section).
- macOS guide; the run on a Mac is pending (#9).
- Open: MySQL evidence (#8), leave the test server as found (#10).

## [#14](https://github.com/Crypto-TII/FANNG-MPC/issues/14) Project rules — branch `feature/14-project-rules`, stacked on #7, PR → `develop` after the #7 PR: to open
- `chore` P1 [#15](https://github.com/Crypto-TII/FANNG-MPC/issues/15): `develop` branch, commit convention, `CLAUDE.md` and `.claude/agents` (docs-qa, skeptic), agent material moved to `architecture/claude/`, this changelog and `CHANGES.md`, the development flow on the architecture page; `killall` → `pkill`; two unused files removed.
- `chore` P2 [#16](https://github.com/Crypto-TII/FANNG-MPC/issues/16): GitHub labels, parent issues with sub-issues (#7 to #23).
- `feat` P1 [#18](https://github.com/Crypto-TII/FANNG-MPC/issues/18): converter image pinned by tag; 17/17 converter tests pass (IPv6 on, MySQL 8.4).
- `feat` P1 [#19](https://github.com/Crypto-TII/FANNG-MPC/issues/19): mock converter, triple check program, cases C1–C6; C2, C3, C4 pass, `--corrupt` fails as it must.
- `test` P3 [#24](https://github.com/Crypto-TII/FANNG-MPC/issues/24): case C5, the real converter end to end with mock dealers; passes, `--corrupt` fails as it must.
- `ci` P1 [#21](https://github.com/Crypto-TII/FANNG-MPC/issues/21): GitHub Actions workflow; C1 runs each program with its group's options, 10 minutes each; 39 pass, `test_math` and three others skipped for `scasm` speed (#25, parent issue #27).
- `docs` P1 [#23](https://github.com/Crypto-TII/FANNG-MPC/issues/23): test-case and converter guide, Mac guide moved to `MD-Files/`, scope line (Python compiler only) in README and `CLAUDE.md`.

<!-- Link forms: PR https://github.com/Crypto-TII/FANNG-MPC/pull/<n> · tag https://github.com/Crypto-TII/FANNG-MPC/releases/tag/<tag> -->
