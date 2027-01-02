# Running a program, and measuring it honestly

How to start the players, what the options of `Player.x` do, and how to get a time that means something. For writing programs, see the [language guide](mamba-language-guide.md).

## Start the players
Start a container with a test set. For a first try use `fanng-mpc:testmode`, to measure use `fanng-mpc:strict`:
```bash
docker run --rm -it -e FANNG_SET=1 fanng-mpc:testmode
```
In it, one script starts all players:
```bash
./compile.sh Programs/guide_vectors
Scripts/run-online.sh Programs/guide_vectors
```
The output of player `i` is in `Scripts/logs/i`. A new run adds to these files: run `rm -f Scripts/logs/*` before each one. Options go in front of the program, all in one pair of quotes:
```bash
Scripts/run-online.sh "-min 20000,100,20000 Programs/guide_vectors"
```
On several machines, each player starts `./Player.x <i> Programs/<name>` itself, see [your own set-up](security-settings.md#your-own-certificates-and-keys).

## Options of `Player.x`

| Option | What it does | Same for all players? |
|---|---|---|
| `-min t,s,b` | The program waits until `t` triples, `s` squares and `b` bits are ready | yes |
| `-max t,s,b` | Making triples, squares and bits stops after so many. 0 means no limit. With `-mode offline`: how much to make | yes |
| `-maxI n` | The same for input masks | yes |
| `-mode`, `-batch`, and the amounts of other material | Make material in one run and use it in another, see [offline-online.md](offline-online.md) | yes |
| `-memory old` | Starts with the memory that the last run left in `Data/Memory-P<i>`. The default is `empty`. Read [keys between runs](keys-between-runs.md) first | yes |
| `-f n` | Number of threads that make FHE ciphertexts, full threshold only. The default is 2. `run-online.sh` uses 1, `offline-online.sh` the default | yes |
| `-dOT` | No oblivious transfer. Faster and less memory, but conversions to `sregint` and garbled circuits do not work | yes |
| `-pnb n` | Player `i` listens on port `n + i`. The default is 5000 | yes |
| `-pns a,b,...` | A port for each player, instead of `-pnb` | yes |
| `-v n` | More output: above 0 about the offline phase, below 0 about the online phase | no |

`./Player.x` without arguments prints all of them.

## Why a simple timing is wrong
`start_timer(k)` and `stop_timer(k)` measure what is between them, and `Total Time` is for the whole run. Four things spoil these numbers:

1. **Waiting for material.** In the normal mode the players make triples while the program runs. An instruction that finds none waits, and the timer goes on. So you measure the offline phase too, in a mix that changes from run to run.
2. **The test build.** The default image uses zeros and reuses garbled circuits. It skips work that a real run does, and a test run does not say how much.
3. **No network.** With all players on one machine, a message takes almost no time. Between two cities, a program with 1,000 rounds needs seconds only for waiting.
4. **One machine for all players.** They share its cores. A measurement with three players on four cores shows a lack of cores.

## Measure the online phase
Use the [strict image](security-settings.md#the-strict-image), in which every test switch is off, and one of these two ways:

- **Material from an offline run.** The online run then makes nothing. [`Scripts/offline-online.sh`](offline-online.md#example) does both runs. It takes the amounts of `-max` and `-maxI`; give the other ones in `OFFLINE_FLAGS`, for example `OFFLINE_FLAGS="-dabits 1000" Scripts/offline-online.sh 20000,3000,60000 1000 Programs/<name>`. A program that ran once in the strict image prints the amounts it needs in its last lines. **Reading the batch is part of the measured time, and it can be most of it:** each block is decrypted, and erased on disk before it is used. Shuffles took 6 to 20 times longer this way than with material in memory. So use it to measure what a separate online run really costs, and say so.
- **A stock in memory, with `-min`.** Use this to compare protocols, or FANNG-MPC with another system. Each online thread starts when its stock is there. Take at least what the program needs. It holds only triples, squares and bits. If the program uses private input, `sregint`, `sbit`, conversions or garbled circuits, use an offline run. Material is still made in the background and takes processor time. `-min` can ask for at most 5,000,000 triples and 100,000 squares; more is refused with an error.

Then:
- Put the timer around the part you care about, after the inputs.
- With full threshold, do one run first, in the same container, and do not count it: the first run with new keys also proves the keys, which can take minutes.
- Run it at least five times and give the median with the smallest and largest time.
- Check the results too. A fast wrong answer is easy to miss.

## Add the network
Each thread prints a line such as `Sent 1002 elements in 1002 rounds`. A round is one opening, and all players wait for it. So with a delay of 10 ms from player to player, 1,000 rounds take 10 seconds more at least.

The line leaves out the work of `sregint`, `sbit` and conversions, and the checks of opened values. Every opening is checked before the program uses it. That adds one exchange of messages, or five with full threshold, see [the cost of the checks](revealing-values.md#the-cost-and-the-setting). So the real waiting time is higher. Measure on real machines, or with an artificial delay, before you compare with another system.

Fewer rounds help most. [Vectors](mamba-language-guide.md#9-vectors-and-timers) put many operations in one round.

## Measure the offline phase
Time a run with `-mode offline` for the amounts that the program needs. With full threshold this is most of the cost: for a small program it can be minutes against seconds. Matrix triples come from dealers and are made elsewhere: say so, and give their time apart.

## What to report
- The version or commit, and that every test switch was off.
- The sharing, the number of players, how many may cheat, and the size of the prime.
- Online and offline time apart, with the amounts of material.
- Rounds, and the delay and bandwidth of the network.
- Processor, cores for each player, memory, and the number of threads.
- Number of runs, median, smallest and largest.

Examples of such measurements: [shuffles](permutation-lib-design.md#cost), [DPFs](dpf.md), [the LeNet demo](lenet-demo.md#what-it-takes).
