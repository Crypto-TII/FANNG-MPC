# How we build FANNG-MPC

Version 1.0, 2026-12-27. For everyone who works on the project.

1. [The path of a change](#1-the-path-of-a-change)
2. [The keywords: fix, feat, chore ...](#2-the-keywords-fix-feat-chore-)
3. [Branches and merges](#3-branches-and-merges)
4. [Issues and priorities](#4-issues-and-priorities)
5. [Version numbers](#5-version-numbers)
6. [The changelog](#6-the-changelog)
7. [The software factory](#7-the-software-factory)
8. [Where everything is](#8-where-everything-is)
9. [Small dictionary](#9-small-dictionary)

## 1. The path of a change

1. A goal becomes a **parent issue** on GitHub. Its pieces are **sub-issues**.
2. The parent issue gets **one branch**. Each sub-issue becomes **one commit**: code, test and docs together.
3. All checks run in Docker. Someone else looks for mistakes.
4. The branch becomes a **pull request**, and another person reviews it.
5. A maintainer merges it.
6. When enough is in `develop`, it becomes a **release** on `master` with a version number.

## 2. The keywords: fix, feat, chore ...

They come from a public standard, [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/). It defines `fix` and `feat` and allows others. The others we use come from the habits of the Angular project.

Why use them: you see at once what kind of change it is, without opening it.

How a title is built:

```text
fix(compiler): or_op accepts the third argument again (#12)
 |      |              |                                |
 kind   part of the    what changed                     issue number
        project
```

| Keyword | Means | Example |
|---|---|---|
| `fix` | Something was wrong and now works | `fix(compiler): a Python loop over a matrix ends after its last row (#52)` |
| `feat` | Something new that a user can do | `feat(runtime): report how much offline material a program uses (#76)` |
| `perf` | Same results, but faster or with less memory | `perf(gc): circuit sort in n log n, same gate order (#51)` |
| `refactor` | Code is cleaner, behaviour is the same | `refactor: delete three CMake files that nothing uses (#49)` |
| `test` | Only tests | `test: test cases check results, not only exit codes (#48)` |
| `docs` | Only text for readers | `docs: OpenSSL 3.5 in the changelog (#15)` |
| `build` | How the program is built, and which libraries | `build: OpenSSL 3.5.10, the long-term release, in place of 1.1.1 (#7)` |
| `ci` | The automatic checks on GitHub | `ci: at most two hours for a pull request (#21)` |
| `chore` | Housekeeping that fits nowhere else | `chore: project rules: development flow on the architecture page and CHANGES.md (#15)` |

- The part in brackets is optional. We use, for example, `compiler`, `runtime`, `docker`, `network`, `offline`, `converter`, `nn`.
- If a change fits two keywords, take the one a user would notice: `fix` or `feat` before `refactor`.
- An exclamation mark, `feat!:`, means: this breaks how people use it today.
- Issues, commits and pull requests all start in the same way. A commit ends with its sub-issue, a pull request with its parent issue. The title of an issue has no number at the end.

## 3. Branches and merges

This is [git flow](https://nvie.com/posts/a-successful-git-branching-model/), a public model from 2010, made a little simpler.

| Branch | What it holds | Starts from | Goes into | Button on GitHub |
|---|---|---|---|---|
| `master` | Releases only | | | |
| `develop` | Finished work for the next release | | `master`, at a release; then `master` back into `develop` | Squash and merge, then a merge commit |
| `feature/<issue>-<name>` | One parent issue | `develop` | `develop` | Create a merge commit |
| `bugfix/<issue>-<name>` | A bug that is not released yet | `develop` | `develop` | Create a merge commit |
| `hotfix/<issue>-<name>` | A bug in a release | `master` | `master`, then `master` into `develop` | Squash and merge, then a merge commit |

- **Squash** makes one commit out of many, so `master` stays short: one line for each release or hotfix.
- A **merge commit** keeps every commit, so `develop` shows each sub-issue.
- GitHub asks for one approval before a merge into `master` or `develop`. Nobody can approve their own pull request.

Text for a squash: the title names the parent issue, the description lists its sub-issues.

```text
fix: compiler and unit-test bugs (#11)

* fix(compiler): or_op, mul_op and xor_op accept the unused third argument again (#12)
* fix(test): the unit tests compile again (#13)
```

**Stacked pull requests.** When work B needs work A, B's pull request points at A's branch and not at `develop`. Merge them in order, and press "Delete branch" after each one: GitHub then points the next one at the right place.

**Known price of squashing.** Git does not see that the squashed commit and the old commits are the same work. Later branches that hold the old commits then show conflicts. This is normal: merge the target branch into the later branch, keep the work of both, and check that the later branch loses nothing.

## 4. Issues and priorities

- **Parent issue:** a goal, with its "Definition of Done". **Sub-issue:** one piece of it, with a command that shows it is done.
- Types on GitHub: Task, Bug, Feature.
- `P1`: needed for the release. `P2`: important, not blocking. `P3`: when there is time.
- A comment in a review is not an issue. It is fixed in the pull request where it was made, with an extra commit that names the same sub-issue.

## 5. Version numbers

From [Semantic Versioning](https://semver.org/): three numbers, for example `0.2.1`.

| Number | Goes up when | With us |
|---|---|---|
| last (0.2.**1**) | Only `fix` | 0.2.1: the bug fixes |
| middle (0.**3**.0) | A `feat` is in it | 0.3.0 (planned): Docker, offline and online runs |
| first (**1**.0.0) | Something breaks for users, or it is declared stable | Not yet. While it is 0, anything may still change |

A release has a **tag** on `master`, such as `v0.2.0`, and lines in [CHANGES.md](../../CHANGES.md).

## 6. The changelog

[CHANGES.md](../../CHANGES.md) tells users what each version brings. It is part of the work, not something for later:

- **One line is one effect that a user can notice**, with its issue number. It is not a list of commits.
- **Write for a reader who has never seen the code.** Start with the effect in bold. Then say what went wrong before, who is concerned and what to do. Explain a technical word, or add it to the word list at the top of the page.
- Each version starts with *In short*: what it is about and who should upgrade.
- The line is written in the same commit as the change, in the section of the release it goes into ("Unreleased" if none is planned).
- If someone has to do something after an upgrade, for example make new keys, it is a numbered step under "What you must do".
- At a release, the lines move under the version number. The same text becomes the release notes on GitHub.

| Keyword | Line in CHANGES.md? |
|---|---|
| `fix`, `feat` | Yes |
| `perf` | Yes, if a user can notice it. Give the measured numbers |
| `build`, `docs`, `ci` | Only if it changes something for users or contributors |
| `refactor`, `test`, `chore` | Usually no |

## 7. The software factory

"Software factory" is an old term: [Hitachi used it in 1969](https://en.wikipedia.org/wiki/Software_factory). The idea is that software moves through fixed stations, and each station hands over something you can check. These are our stations:

| Station | Who | What it hands over |
|---|---|---|
| 1. Goal | Maintainer | A parent issue, and what "done" means |
| 2. Brief | Maintainer and developer | What is out of scope, and the check that can fail |
| 3. Build | Developer | One commit for each sub-issue |
| 4. Test | Developer, in Docker | The commands and their real output. Tests with a deliberate mistake must fail |
| 5. Doubt | Someone who did not write the change | Why the change could be wrong; where the docs do not match the code |
| 6. Quiz | Maintainer | Five questions about the change, answered in their own words |
| 7. Review | Another person, and the checks on GitHub | Comments, then an approval |
| 8. Merge and release | Maintainer | The change in `develop` or `master`, a tag, a line in `CHANGES.md` |

Why so many stations: code can pass its tests while nobody understands it. Stations 2, 5, 6 and 7 are there so that people do.

**Rules that never bend**
- Only a maintainer merges and tags.
- No test, security parameter or MAC check is made weaker to get a green result.
- No keys, shares or passwords in logs, evidence or commits.
- "Done" means a check ran and its output is there. What was not checked is written down.

**What is not enforced today**
- GitHub enforces the approval. Nothing enforces the brief, the evidence or the quiz: they depend on us.
- The automatic checks (`.github/workflows/tests.yml`) run a short set of the test cases on a pull request, and a larger set when something reaches `develop`. Drafts and changes of docs alone start none. The weekly run starts once the file is on `master`.

## 8. Where everything is

| What | Where |
|---|---|
| Short rules for contributors | [README.md](../../README.md), "How we organise the work" |
| Drawing of the flow | [architecture page](../index.html#sdlc), "How we develop on GitHub" |
| Templates for issues and pull requests | [.github/](../../.github/) |
| Test cases and how to run them | [test cases and converter](../../MD-Files/test-cases-and-converter.md) |
| What each release brings | [CHANGES.md](../../CHANGES.md) |

## 9. Small dictionary

- **Pull request (PR):** a request to bring a branch into another one. GitLab calls it a merge request (MR). Same thing.
- **CI:** checks that GitHub runs by itself, for example on a pull request.
- **Conflict:** two branches changed the same lines, and a person must say which version counts.
- **Tag:** a name for one exact state of the code, such as `v0.2.0`.
- **Evidence:** the command that was run and what it printed.
- **Stabilise:** run every check again on the final state, before the pull request.

## Changes of this page

- 1.0 (2026-12-27): first version.
