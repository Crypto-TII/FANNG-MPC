# #7 evidence: .gitignore

Method: the real outputs of a build and a test run on maia (the image's files plus `docker diff` of the #7 baseline container), minus the tracked files: 510 files. Each one is checked with `git check-ignore --no-index`.

## Not ignored, after the change

```
Scripts/logs
baseline.sh
```

- `Scripts/logs` is the folder; its files are ignored by `Scripts/logs/.gitignore`.
- `baseline.sh` is the #7 runner mounted into the container; it is not part of the repo.

Before the change, 11 `Test/*.x` and 43 `Programs/<name>/<name>` files showed up as new.

## Tracked files that match an ignore rule (`git ls-files -ci --exclude-standard`)

```
before: 32   after: 7
> Programs/test_matrix_triple_lib/test_matrix_triple_lib
```

- The 26 `Assembler/tests/**/*.asm` files are hand-written test inputs that `*.asm` used to hide; they are no longer ignored.
- `Programs/test_matrix_triple_lib/test_matrix_triple_lib` is a compiler output that was committed by mistake. It stays tracked; nothing is deleted. `git ls-files` count unchanged: 61403.

## Also

- Removed a stray `=======` line left from an old merge, and the second copy of the "Temporary files" block.
