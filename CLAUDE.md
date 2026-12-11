# FANNG-MPC: rules for coding agents

Read this first. Humans start with the [README](README.md) and the [architecture page](architecture/index.html).

## The project in five lines
- FANNG-MPC is a SCALE-MAMBA fork for private neural-network inference with MPC.
- Compiler: Python 2 (`Compiler/`). Assembler: Rust `scasm` (`Assembler/`). Runtime: C++ (`src/`), run as `Player.x`.
- **Scope: only the Python compiler (MAMBA) is maintained.** The README says so ("new additions target Mamba rather than the rust compiler"). Rust problems go to #27 (P3), which starts only after a talk with the owner.
- The Docker image (`Dockerfile`, `docker/`, `docker-compose.yml`) is the supported way to build and test.
- Material such as matrix triples can come from the separate [FANNG-MPC-Converter](https://github.com/Crypto-TII/FANNG-MPC-Converter), pinned by tag, never as a submodule.
- The image is built in **test mode** (`src/config.h`); it is not for production.

## How we work
The flow is drawn on the architecture page, section "How we develop on GitHub".
- Work is GitHub issues only; no other numbering. A **parent issue** holds a goal; its **sub-issues** (GitHub's own sub-issue link) are the pieces of work. Each has a priority label (`P1`–`P3`) and a GitHub issue type (Task, Bug, Feature). Templates are in `.github/ISSUE_TEMPLATE/`.
- Titles of issues, commits and pull requests follow [Conventional Commits](https://www.conventionalcommits.org/): `type(area): what`, for example `fix(compiler): or_op fails when PreOpL passes a third argument`.
- One branch per parent issue, named as in git flow: `feature/<issue>-<short-name>` from `develop`; `bugfix/<issue>-<short-name>` from `develop` for a bug not yet released; `hotfix/<issue>-<short-name>` from `master` for a bug in a release. The version goes only in the tag.
- **One commit per sub-issue**: code, test and docs together, the issue number at the end: `fix(compiler): restore the third argument of or_op (#12)`.
- Parent issue → `develop`: pull request, merge commit. `develop` → `master`: squash, tag, then merge `master` back into `develop`.
- Agents prepare branches and pull-request texts. **Only a person pushes, opens, merges and tags.** No agent merges anything on a remote.
- No agent attribution in commits or pull requests (no "Generated with", no `Co-Authored-By`).

## Before a parent issue is done (stabilisation)
1. Re-run every check of the parent issue, in Docker, on an x86-64 machine with AES-NI, PCLMUL, SSE4.1, AVX, BMI2 and ADX.
2. Run the `docs-qa` agent: the docs must match what the code does.
3. For crypto or protocol changes, run the `skeptic` agent.
4. Add a line to [the changelog](architecture/claude/CHANGELOG.md); release-level changes go to [CHANGES.md](CHANGES.md).
5. Report, then the owner's quiz on the change.

## Before you run or change anything
- Read the README's first section, this file and the `MD-Files/` page of the part you touch. Check that your plan fits the scope above.
- Before you run a test, find which tools it calls (`compile.sh` calls `compile-new.sh`, which uses Rust `scasm`; `compile-old.sh` uses only Python).
- A run that is much slower than its baseline, or idle for 10 minutes, is a finding: stop it, rerun a smaller case, find the cause. Never wait for a long limit.

## Rules
- Tests run only in Docker. Leave a shared machine as you found it: remove only what you created.
- Never weaken a test, a security parameter or the MAC check to get a green result. Say so and stop.
- Never put keys, shares, MAC keys or passwords in logs, evidence or commits.
- Delete files only when the owner agreed, with `git rm`.
- User docs (README, `MD-Files/`, the architecture page) never mention agents. Agent material lives in [`architecture/claude/`](architecture/claude/): the work list, plans, evidence and changelog.
- Write plainly: short sentences, no filler, commands that were actually run.
