<!-- FANNG-MPC pull request template, version 1.3 (2027-01-01). Change the version when you change this file.
     Remove the sections and checklist lines that do not apply, for example for a small docs fix. A crypto or protocol change keeps them all. -->

#### **Context / Problem Description**

What is wrong or missing today, and why it matters.
This change addresses the following primary issues:
1. **Issue one:** description
2. **Issue two:** description

**Parent issue:** #<n>   **Sub-issues:** #<n>, #<n>

---

#### **Proposed Solution**

This pull request introduces the following changes, one commit per sub-issue:
1. **`type(area): summary (#<n>)`:** description
2. **`type(area): summary (#<n>)`:**
   * item 1
   * item 2

**Scope:** the Python compiler is maintained. We fix `scasm` but do not extend it. Say here if anything depends on the Rust `scasm` assembler.

---

#### **Expected Outcome / Results**

Commands that were actually run, and their output:
```text
# e.g. docker/run-case.sh C3
```

Not checked, or known limits:
* item

---

#### **How to test the changes?**

1. Check out this branch.
2. Make sure Docker runs on an x86-64 machine with AES-NI, PCLMUL, SSE4.1, AVX and BMI2.
3. Build the image: `docker build -t fanng-mpc:testmode .`
4. **Test case 1: `docker/run-case.sh C<n>`**
   * **Observe:** what the run prints.
   * **Verify:** what shows it worked.

---

#### **Pull Request Checklist**

- [ ] One commit per sub-issue, [Conventional Commits](https://www.conventionalcommits.org/) with the issue at the end (`fix(compiler): … (#12)`).
- [ ] The code follows the style of the files it touches (Python 2 in `Compiler/`, C++ in `src/`).
- [ ] I have reviewed my own diff.
- [ ] I have added or updated tests (`Programs/`, `Test/`, `docker/run-case.sh`).
- [ ] All checks of the parent issue pass in Docker on x86-64; the output is above.
- [ ] No test, security parameter or MAC check was weakened.
- [ ] No keys, shares, MAC keys or passwords in logs, evidence or commits.
- [ ] Crypto or protocol change: a second reviewer argued against it, and the answers are above.
- [ ] The docs match the code (README, `MD-Files/`, `architecture/index.html`).
- [ ] `CHANGES.md` has a line for every effect that a user can notice.
- [ ] The CI run on this pull request passes, and I have read its log.

**Required reviewers:** @ajithsureshtii, @abdelrahamanaly (the author cannot review their own pull request; ask the other one).
