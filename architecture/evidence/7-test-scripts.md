# #7 evidence: safer test scripts

## run_tests.sh takes a range

Old and new scripts run with `cp`, `rm` and the test scripts stubbed to print which script each set runs:

```
all sets default: IDENTICAL (27 sets)
all sets test_wasm: IDENTICAL (27 sets)
$ run_tests.sh 1 1
set 1 -> test
$ run_tests.sh test_wasm 20 21
set 20 -> test_wasm_32
set 21 -> test_wasm_32
$ run_tests.sh 25 25
set 25 -> test-n-10
```

## The kill hits only our own players

On maia, in a throwaway container: decoys owned by root and by our user, including the look-alike names `PlayerX` and `my-Player`. Then the new line from `Scripts/run-common.sh`:

```
BEFORE
root     PlayerBinary.x
fanng    PlayerBinary.x
fanng    Player.x
fanng    PlayerX
fanng    my-Player
bash: line 1:    32 Killed                  nohup ./$n 300 > /dev/null 2>&1
bash: line 1:    28 Killed                  nohup ./$n 300 > /dev/null 2>&1
AFTER
root     PlayerBinary.x
fanng    PlayerX
fanng    my-Player
```

- Before, `ps -ef | grep -i Player | ... kill -9` targeted every process on the host whose command line contains "player", for any user.
- `Scripts/run-online-interactive-with-answers.sh` uses `killall`, which only reaches other users' processes when run as root. Left as is.
