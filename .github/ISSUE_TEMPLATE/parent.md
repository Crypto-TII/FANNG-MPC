---
name: Parent issue
about: A larger goal made of sub-issues. Reaches its target branch as one pull request.
title: "type: goal"
labels: ""
---
<!-- FANNG-MPC issue template, version 1.1 (2026-12-27). Change the version when you change this file. -->
<!-- Title: Conventional Commits style, e.g. "fix: compiler and unit-test bugs of v0.2.0". -->

**Priority:** P1 | P2 | P3 *(one label)*
**Reviewers:** @ajithsureshtii and @abdelrahamanaly
**Branch:** `feature/<this issue>-<short-name>` from `develop` (`hotfix/<this issue>-<short-name>` from `master` for a bug in a release)

## Description
*The goal and why, in a few lines. Name the repo(s).*

## Sub-issues
*Added with GitHub's "Create sub-issue", one per commit.*

## Definition of Done
- [ ] All sub-issues closed
- [ ] Every check re-run in Docker on x86-64 with AES-NI, PCLMUL, SSE4.1, AVX and BMI2
- [ ] Docs match the code; crypto or protocol changes argued against by a second reviewer
- [ ] `CHANGES.md` has a line for every effect that a user can notice
- [ ] Pull request merged with a merge commit
