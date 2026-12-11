# Plan 2: converter, test cases, bug fixes, CI, user docs, project rules

Status: agreed on 2026-12-11, after a skeptic review.

## Goal, in short

Anyone can build, run and test FANNG-MPC with Docker, with or without the converter, from docs written for users. The project keeps its own rules, QA and history.

- The converter stays in its own repo, pinned by tag (no submodule), as its own optional image. The docs explain the dependency.
- Mocks: a mock dealer feeds the real converter; a mock converter feeds FANNG directly.
- Test cases, one command each, run on maia: one container or two containers, with or without the converter.
- Bug fixes go first, as their own parent issue into `master`.
- Branches: `develop`, one pull request per parent issue, then `develop` into `master`. Branches and PR texts are prepared first; a maintainer pushes and merges.
- GitHub issues with priority labels.
- CI on GitHub Actions: free, small, maintainable.
- User docs in the style of `README.md` and `MD-Files/`; no orphan README; no mention of Claude.
- Agent material (work list, plans, evidence, changelog) in `architecture/claude/`; `CLAUDE.md` and `.claude/` hold the project rules.
- A docs-QA agent checks the docs against reality, style and wording at the end of every parent issue.

## How work flows

- **Sub-issue:** one large unit of work, one GitHub issue, with a "Done when" check that can fail.
- **Commit:** `type(sub-issue): what` (Conventional Commits: `fix`, `feat`, `docs`, `test`, `ci`, `build`, `chore`). Code, its test, its docs and its evidence go together. No Claude trailer.
- **Parent issue:** one branch. At its end: every check re-run on maia, a docs-QA pass, a skeptic pass for crypto work, a changelog line, a report and a review. Then a PR into `develop`.
- **Pull requests:** parent issue → `develop` with a merge commit (one commit per sub-issue stays visible); the bug-fix parent issue → `master`; release `develop` → `master` squashed into one commit, then `master` merged back into `develop` so the two stay in step.
- **Issues:** one issue per parent issue, its sub-issues as sub-issues; labels `P1`–`P3`. A parent issue's PR closes its sub-issues; the parent issue is closed at the merge.
- **Release:** `develop` into `master`, by a maintainer, tagged. `master` keeps its name.
- **Two change records:** `CHANGES.md` at the repo root, per release, for users (in the style of MP-SPDZ's); `architecture/claude/CHANGELOG.md`, per parent issue and sub-issue, linking PRs and tags (links that survive the squash).

## Parent issues and sub-issues (8)

### #11 · Bug fixes ([#11](https://github.com/Crypto-TII/FANNG-MPC/issues/11)) (branch from `master`, PR into `master`, then `master` merged into `develop`)

Tested in an image built from a `master` worktree with only the Docker files added, so nothing from #7 leaks in.

| Sub-issue | Prio | What | Done when |
|---|---|---|---|
| [#12](https://github.com/Crypto-TII/FANNG-MPC/issues/12) Compiler and test-checker bugs | P1 | Restore `void=None` in `or_op`, `mul_op`, `xor_op` (`Compiler/AdvInteger.py:39,43,51`, removed in v0.2.0). `test_vector.mpc:104` uses `get_triples_vectorized(16)`. `Scripts/test-result.py` stubs `Compiler.triple_lib`, so the checker stops failing on `test_count`. | The 12 programs that fail today pass; the other 31 still pass. |
| [#13](https://github.com/Crypto-TII/FANNG-MPC/issues/13) Unit tests that do not compile | P2 | `Test-Serialization` and `Test-GC_Storage`: template argument `<aBit>` and the renamed base64 functions. `Test-Choicebits`: `Choicebits::create` returns a `shared_ptr`. Test files only. | All three build; `Test-Serialization` and `Test-Choicebits` pass; `Test-GC_Storage` passes against MySQL. |

### #14 · Project rules ([#14](https://github.com/Crypto-TII/FANNG-MPC/issues/14)) (on `develop`)

| Sub-issue | Prio | What | Done when |
|---|---|---|---|
| [#15](https://github.com/Crypto-TII/FANNG-MPC/issues/15) Rules, history and repo tidy-up | P1 | `develop`; commit convention in the README's "How to Contribute"; `CLAUDE.md` and `.claude/` (docs-QA and skeptic agents, the project rules); work list, plans and evidence moved to `architecture/claude/`; `CHANGELOG.md` there, linking PRs and tags; `CHANGES.md` at the root for releases; the development flow (branches, PRs, issues, releases) on the architecture page, with a diagram, and in the README's "How to Contribute". Tidy-up: `killall` → `pkill` in `run-online-interactive-with-answers.sh`; the empty tracked file `Programs/test_matrix_triple_lib/test_matrix_triple_lib` and the never-compiling `Assembler/src/bin/cranelift-ir.rs` removed. | `grep -ri claude` finds nothing outside `architecture/claude/`, `CLAUDE.md` and `.claude/`; no dead links; docs-QA passes. |
| [#16](https://github.com/Crypto-TII/FANNG-MPC/issues/16) GitHub issues | P2 | Labels (`P1`–`P3`), one issue per parent issue with its sub-issues as sub-issues, on Crypto-TII/FANNG-MPC. | Each sub-issue in the work list shows its issue number. |

### #17 · Converter and test cases ([#17](https://github.com/Crypto-TII/FANNG-MPC/issues/17)) 

| Sub-issue | Prio | What | Done when |
|---|---|---|---|
| [#18](https://github.com/Crypto-TII/FANNG-MPC/issues/18) Converter image | P1 | `docker/converter.Dockerfile`, `ARG CONVERTER_TAG` (today `FAANG-MPC-CONVERTER_v0.1.0`). Reproducible: vcpkg checked out at its commit before bootstrap, Boost and pip pinned with checksums, its user created. A short analysis of how the converter fits FANNG goes into the user docs. | Builds on maia (time and size recorded); its `tests` and `tests_mysql` targets pass. PostgreSQL stays out. |
| [#19](https://github.com/Crypto-TII/FANNG-MPC/issues/19) Mocks and test cases C1–C6 | P1 | **Mock converter:** valid convolution triples (A, B and C = conv(A, B), as in `Compiler/matrix_lib.py`) for channels 777777 and 777778, MAC shares under set 18's key, written into FANNG's MySQL `share` table. **Check program:** opens A, B, C and compares C with conv(A, B), with the test switches off. **Real converter (C5):** a valid mock dealer; an adapter on our side that uses FANNG's database (no `DROP SCHEMA`), reads in order and installs the converter's MAC key. **Cases:** C1 one container, set 1; C2 one container, 2 parties + mock converter; C3 two containers; C4 two containers + mock converter; C5 two containers + real converter; C6 MySQL suite. One command per case. | Every case passes on maia with evidence. A deliberately wrong C makes the check fail (negative test). Pass rule per case: exit 0, result check passed, no MAC abort, `share` table empty afterwards. |

### #20 · CI ([#20](https://github.com/Crypto-TII/FANNG-MPC/issues/20)) 

| Sub-issue | Prio | What | Done when |
|---|---|---|---|
| [#21](https://github.com/Crypto-TII/FANNG-MPC/issues/21) GitHub Actions | P2 | On each PR: build the image (Actions cache) and run a short list (a few programs from C1, plus C3 and C4). Weekly and on demand: the full C1 and C2. The converter build (hours) and the MySQL suite (about 6 h) stay on maia: too long for free runners. | The workflows pass `actionlint`; every command in them passed on maia. Their first real run happens after the push. |

### #22 · User docs ([#22](https://github.com/Crypto-TII/FANNG-MPC/issues/22)) 

| Sub-issue | Prio | What | Done when |
|---|---|---|---|
| [#23](https://github.com/Crypto-TII/FANNG-MPC/issues/23) User docs | P1 | Docker, test cases, converter (the tag dependency explained), Mac: merged into `README.md` and `MD-Files/` in their style; `docker/MACOS.md` moves into `MD-Files/`. The architecture page shows the converter and the test cases. | Final docs-QA pass with no open finding; every command in the docs ran on maia. |

### Still open from #7
- #8 evidence after the current MySQL run ([#8](https://github.com/Crypto-TII/FANNG-MPC/issues/8)).
- #10 maia clean-up, last, after #17 and [#10](https://github.com/Crypto-TII/FANNG-MPC/issues/10). #9's Mac run: [#9](https://github.com/Crypto-TII/FANNG-MPC/issues/9).

## Order

#11 → #14 → #17 → #20 → #22 → #10. #7 reaches `develop` first, as one PR.
