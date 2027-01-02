# Troubleshooting

The errors that new users meet, with the message, the cause and the fix. Search this page for a part of your message.

**Where to look.** `Scripts/run-online.sh` writes the output of player `i` to `Scripts/logs/i`. The line that counts starts with `what():`. When one player stops, the others stop too, often with `Receiving error`: that message only says that another player is gone, so read the other logs. The logs grow with every run; delete them before you try again.

**Errors of your own program** (wrong types, loops, vectors, precision) are in the [table of the language guide](mamba-language-guide.md#12-common-mistakes). **Messages about keys and saved values** are in [keys-between-runs.md](keys-between-runs.md#messages).

## Build and start

### The CPU lacks an instruction
```
fanng: CPU lacks 'bmi2'; the binaries would crash (SIGILL).
```
FANNG-MPC needs an x86-64 CPU with AES-NI, PCLMULQDQ, SSE4.1, AVX and BMI2. Outside the image, `Player.x` and `Setup.x` say `This program needs a CPU with AES-NI, ...`. There is no fallback in the code. Use another machine; on a virtual machine, pass the CPU flags of the host through. Macs with an Apple chip need [one extra build option](macos-docker.md).

### The image is not built
```
Unable to find image 'fanng-mpc:check' locally
docker: Error response from daemon: pull access denied for fanng-mpc, repository does not exist ...
```
The images are not on Docker Hub: build them on your machine. The name says which one:

| Image | For | How to build |
|---|---|---|
| `fanng-mpc:testmode` | everything else | [Run with Docker](../README.md#run-with-docker) |
| `fanng-mpc:check` | cases C2, C4 and C5 | [the check image](test-cases.md#the-check-image) |
| `fanng-mpc:strict` | offline and online runs, C7 to C9 | [security-settings.md](security-settings.md#the-strict-image) |
| `fanng-mpc:fault` | C11 | [the fault image](test-cases.md#the-fault-image-c11) |
| `fanng-mpc:lenet` | the LeNet demo | [lenet-demo.md](lenet-demo.md#run-it) |
| `fanng-mpc:standalone` | the converter demo, C10 | [one container with everything](converter.md#one-container-with-everything-c10) |

### The database container stops at once
```
dependency failed to start: container fanng-mpc-db-1 exited (1)
```
`docker compose --profile db logs db` then shows `Database is uninitialized and password option is not specified`. The password is missing: copy `.env.sample` to `.env` and set `MYSQL_ROOT_PASSWORD`. If Compose says `no service selected`, the command has no `--profile`.

### A native installation does not find its libraries
```
./PlayerBinary.x: error while loading shared libraries: libssl.so.3: cannot open shared object file
```
Every new shell needs the library paths: `source installation/export-variables.txt`.
```
Makefile:1: ../CONFIG.mine: No such file or directory
```
`compile.sh` also builds the runtime, and `CONFIG.mine` is missing. If you see `cannot open user: No such file` instead, `CONFIG.mine` still holds the example path `/users/<user>/<repo>`. Set `ROOT` and `OSSL` as in step 3 of the [manual installation](../installation/installation-guide.md#manual-installation), or run `installation/setup-project.sh`.

### There is no test set in Data/, or another one
```
IOError: [Errno 2] No such file or directory: 'Data/SharingData.txt'
what():  File Error : Data/NetworkData.txt
```
The compiler and `Player.x` both read `Data/`. In Docker add `-e FANNG_SET=1`. Without Docker:
```bash
cp Auto-Test-Data/1/* Data/
cp Auto-Test-Data/Cert-Store/* Cert-Store/
```
```
fanng: Data/ holds keys of another set; empty it before you load test set 18
```
You keep `Data/` on a volume or in a folder that holds another set. Use an empty one for each set. The entry script does not overwrite keys.

## Compile

### The program is not found, or not compiled
```
IOError: [Errno 2] No such file or directory: 'Programs/nosuch/nosuch'
```
A program is a folder, `Programs/<name>`, with the file `<name>.mpc` in it. Give the folder, from the root of the repository: `./compile.sh Programs/<name>`.
```
what():  File Error : Missing 'Programs/tutorial/tutorial.sch'. Did you compile 'tutorial'?
```
Compile first, in the same container: with `docker run --rm` the compiled files are gone when the container ends. When a compilation fails, the old files are deleted too.

### A secret value is printed
```
Compiler.exceptions.CompilerError: ('Cannot print secret value:', s0)
```
Only opened values can be printed: `print_ln('%s', a.reveal())`. `reveal()` shows the value to all players.

## Run

### The prime is too small
```
Compiler.exceptions.CompilerError: Inadequate bit length 32 for prime, program requires 124 bits
```
The compiler checks the prime in `Data/SharingData.txt`. If you compile with one test set and run with another, `Player.x` finds it: `Tape requires prime of bit length 124`, then `Invalid Params`. Compile again after you change the set. Test sets 20, 21, 26 and 27 have a 32-bit prime, the other sets one of 128 or 129 bits. Take one of the others, or see [Constants and the size of the prime](mamba-language-guide.md#constants-and-the-size-of-the-prime).

### A player waits and prints nothing
```
Loading program 0 from Programs/tutorial/tutorial-0.bc
```
If this stays the last line, the player waits for the others. It waits without a time limit for a machine that answers, so a player may start late. An unknown host name stops it after a minute, with `set_up_socket:getaddrinfo`. A machine that cannot be reached stops it with `Set_up_socket:connect`. Check that:
- all players run. `Scripts/run-online.sh` starts them all on one machine;
- `Data/NetworkData.txt` has the right address of each player, and the ports are open between the machines: 5000 plus the number of the player;
- no old player is left on this machine. `Scripts/run-online.sh` stops old ones of the same user first. With `-pnb 6000`, the same for all players, you use other ports.

The reason is printed late when the output goes to a file. Start the player in a terminal, with `-v 3`, to see it:
```
C: Player 0 connecting to player 1 on connection 0 at address 127.0.0.1 for thread 0 on port 5001
Binding to socket on 5000 failed, trying again in a second ...
Getaddrinfo on <this machine> has returned 'Temporary failure in name resolution' for <host> trying again in a second ...
```
The first line names the player that is missing, the second a port that is in use, the third a wrong host name.

With `-mode offline` or `-mode online` the wait ends after 5 minutes:
```
The players did not connect in time: do all of them run with the same -mode?
```
On sets with MACs or OT, a player that refuses to start tells the others: they then stop with `player 0 cannot start: see its own message`.

### The players do not fit together
```
what():  Some value is mismatched
```
The number of the player is too high (the first is 0), or `Data/NetworkData.txt` and `Data/SharingData.txt` are for different numbers of players. Load one test set completely.
```
what():  player 1 has other settings: 'amounts 1000 1000 1000 0 0 0 0 0', here 'amounts 1 1 1 0 0 0 0 0'
```
All players need the same options, batch and compiled program. The offline and online modes check this on all sets, the normal mode only on sets with MACs or OT. Nothing was used: start again with the same options.

If the message names `encrypted MAC keys` or `base OTs`, the files in `Data/` are not from the same first run: all players need [new keys](keys-between-runs.md#new-keys).

### Receiving error
```
what():  Receiving error
what():  Networking-Error : Receiving error - connection closed by peer
```
Another player is gone. This is almost never the cause. Look for the first `what():` in the logs of the **other** players. If none of them has one, that player was killed: often the machine had no memory left (`docker inspect` shows `"OOMKilled": true`, or look in `dmesg`), or the network failed. On a Mac with an Apple chip, the image was built without [the extra option](macos-docker.md).

### Mac Fail, or Hash Fail
```
what():  Mac Fail: a player sent wrong data, or the material was made with another MAC key. ...
what():  Hash Fail
```
The check of the opened values failed: the shares of the players do not fit together. `Mac Fail` comes on full threshold sets only. `Hash Fail` can come on every set, also when the players did not all receive the same message. Usual causes, without a cheater:
- Shares, memory or triples were made under other keys, or `Data/MKey-<i>.key` was changed by hand.
- On a Mac with an Apple chip: the image was built without [the extra option](macos-docker.md).
- The players run different programs, or programs compiled for another prime. On sets with MACs or OT this stops earlier, with `has other settings`.

Different rows of stored material have a message of their own: `the players loaded different rows of stored shares ...`.

If none of these fits, a player or the network changed a message. The run stops before a wrong result is used. Afterwards, delete the stored material, and on sets with MACs or OT make [new keys](offline-online.md#new-keys-after-a-failed-run). Do not try again with the old ones: a failed check can show a part of them.

### An input file is missing
```
what():  File Error : Data/P2-nosuch.txt cannot be opened for channel 1000
```
A program that opens channels asks each player `What will the channel be used for? (i/o)` and `Introduce filepath:`. If a run stops at such a question, it waits for you. `Scripts/run-online-interactive-with-answers.sh` gives the answers; it puts `P<player>-` in front of each `.txt` file, and the files are in `Data/`. See [input-output.md](input-output.md#non-interactive-use-of-the-inputoutput-filesystem).

## Storage and stored material

### MySQL cannot be reached
```
what():  Can't connect to MySQL server on '127.0.0.1:3306' (111)
what():  Access denied for user 'root'@'...' (using password: YES)
```
`Data/StorageConfig-P<i>.txt` holds the address, the user and the password, see [storage-config-file.md](storage-config-file.md). Inside a container `127.0.0.1` is the container itself. The `db` profile of Compose writes these files for you, with the address `db`; its database has no port on the host.

### The program needs MySQL, or finds no triples
```
what():  storing or loading preprocessed material needs Storage_type=MySQLDatabase in the storage config
```
Test sets store in files. Beaver triples, matrix triples, bounded randomness and daBits that a program stores or loads itself need MySQL. Run the program with the `db` profile, for example:
```bash
docker compose --profile db run --rm fanng bash -c './compile.sh Programs/test_triple_lib && Scripts/run-online.sh Programs/test_triple_lib'
```
```
what():  Requested 104 but 0 available elements for your Triple
```
The `share` table holds too few matrix triples. The players do not make them: they come from the [converter](converter.md#matrix-triples-and-the-converter), or from the mock converter in tests. `docker/run-case.sh C2` shows a run that works.

### The build is wrong for the offline and online modes
```
what():  -mode offline and -mode online need a build with every test switch of src/config.h set to 0
```
The default image is a test build that returns zeros. Build `fanng-mpc:strict` as in [security-settings.md](security-settings.md#the-strict-image).

### A batch has run out, or is refused
```
what():  batch 3812fe00059516705733325749bc0286 has no more bits for thread 0: make a larger one with -mode offline
```
The batch was too small. A run of the same program prints the amounts it needs, see [how to find the amounts](offline-online.md#how-to-find-the-amounts). The batch is now lost:
```
what():  batch 3812fe00059516705733325749bc0286 is 'in use': a run on it did not end cleanly, so it cannot be used any more. ...
```
Make a new one. On sets with MACs or OT the keys are lost too, see the next point.

### `Player 0 cannot start: a run with the MAC keys or choice bits in Data/ did not end cleanly`
An earlier run failed a check, crashed, was killed or lost a connection. On sets with MACs or OT this stops every mode, also the normal one. This is a protection, not a fault: a failed check can show a cheater the keys. Then **every** player makes new keys on its own machine, here player 0:
```bash
python2 Scripts/install-mac-key.py 0 --new
```
When dealers made the MAC key, use `--replace` with a new share from them. Then delete what was stored under the old keys, and start with `-memory empty`, see [New keys after a failed run](offline-online.md#new-keys-after-a-failed-run). For tests with the public keys there is [a shorter way](offline-online.md#a-clean-new-run-with-the-same-test-keys).

### Saved memory or shares are refused
```
what():  Data/Memory-P0 was made under other MAC keys, or by a version that did not keep them: ...
what():  the shares on channel 1000 were stored under other MAC keys, or by a version that did not name them: ...
```
On full threshold sets, saved values work only with the keys they were made under. All messages of this kind, with what to do, are in [keys-between-runs.md](keys-between-runs.md#messages).

## Not on this page?
Search the [issues](https://github.com/Crypto-TII/FANNG-MPC/issues), or open one with the program, the test set, the command and the `what():` line of the player that stopped first. Never post files from `Data/`: they hold keys and shares.
