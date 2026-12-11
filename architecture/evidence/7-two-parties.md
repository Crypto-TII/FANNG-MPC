# #7 evidence: two parties, two containers

On maia, image `fanng-claude:e1` (sha256:8c34e2dedbd8…), built from this branch. Test set 18: two parties, full threshold, 128-bit prime (the paper's setting). Each player runs in its own container; they reach each other by container name on the internal network only.

```
$ FANNG_IMAGE=fanng-claude:e1 docker compose -p fanng-claude-t15 --profile two-party up --abort-on-container-exit --exit-code-from p0
p0-1  | fanng: TEST MODE: zero triples/daBits/shares and reused garbled circuits (src/config.h). Not secure; never use with real data.
p1-1  | fanng: TEST MODE: zero triples/daBits/shares and reused garbled circuits (src/config.h). Not secure; never use with real data.
p0-1  | All connections now done
p1-1  | All connections now done
p0-1  | Total Time (with thread locking) = 214.304 seconds
p1-1  | Total Time (with thread locking) = 214.305 seconds
p0-1  | End of prog
p1-1  | End of prog
[Kp0-1 exited with code 0
--- test-result.py on player 0 (address, value):
13 1234 22 0 23 1 24 2 25 10 26 11 31 99 32 99 33 50 34 49 35 99 36 98 37 48 41 99 44 49 47 49 50 33 51 0 
$ echo $?
0
```

`test-result.py` exits 0 only when every listed memory address holds the value the program's `test()` calls expect; it ran in player 0's container after the run.

## Runs

1. First run: the protocol finished (`End of prog` on both, 205 s), but the check failed with `ImportError: No module named Compiler.core`: `test-result.py` needs the repo root on `PYTHONPATH`, as `Scripts/test.sh` sets it. Fixed in the compose command.
2. Second run: above, exit 0.

## Notes

- Most of the 214 s is the FHE offline phase producing triples, squares and bits for 2 parties; test mode does not skip it.
- No port is published; `docker compose down -v` removed the containers and the network after the run.
