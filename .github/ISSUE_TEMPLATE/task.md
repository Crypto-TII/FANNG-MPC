---
name: Task or bug
about: One piece of work that ends in one commit. Add it as a sub-issue of its parent issue.
title: "type(area): what changes"
labels: ""
---
<!-- FANNG-MPC issue template, version 1.1 (2026-12-27). Change the version when you change this file. -->
<!-- Title: Conventional Commits style, e.g. "fix(compiler): or_op fails when PreOpL passes a third argument". Types: feat, fix, perf, refactor, test, docs, build, ci, chore. Areas: compiler, runtime, scasm, docker, test, ci, docs. -->

**Parent:** #<n>
**Priority:** P1 | P2 | P3 *(one label)*
**Reviewers:** @ajithsureshtii and @abdelrahamanaly *(the one who did not write it)*

## Description
*What changes and why, in a few lines. Name the parts: compiler (Python), runtime (C++), Docker, test scripts, docs.*

## Acceptance criteria
1. *Something a test or a reviewer can check: a command and its expected output.*
2. …

## Methodology *(crypto or protocol changes only)*
*How the risky part is done and checked: what a person checks line by line, which test shows a wrong value or a MAC failure is caught.*

## Definition of Ready
- [ ] Description and acceptance criteria written
- [ ] Priority label, reviewers and parent issue set
- [ ] What it needs from other issues exists or is mocked
- [ ] No open questions

## Definition of Done
- [ ] Acceptance criteria met; tests added and passing in Docker on x86-64
- [ ] One commit, `type(area): summary (#<this issue>)`
- [ ] Pull request approved by the other reviewer, threads resolved, merged
- [ ] Docs updated in the same commit
- [ ] Issue closed

## Plan
*Agreed with the owner before coding, as checkboxes here.*
