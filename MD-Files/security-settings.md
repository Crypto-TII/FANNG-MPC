# Security settings for real use

The Docker image and the demo are for tests: they use zero triples and public keys. This test mode is the default. FANNG-MPC is research code: these settings are needed for real data, but they do not replace a review of your own use. This page lists what to set before you use real data. Work through it, then through the [checklist](#checklist).

## Who can be stopped by what
You choose the sharing with `Setup.x`. The choice says how many players may work together against the others:

| Sharing | Players | Who may cheat together | What finds the cheating |
|---|---|---|---|
| 0, Full threshold | 2 or more | all players but one | a MAC on every shared value |
| 1, Shamir | 3 or more | up to `t` players, `t` less than half of all | the shares of an opened value must fit together |
| 2, Replicated | 3 or more | up to `t` as above, or exactly the groups you list | as Shamir |
| 3, Q2 matrix (MSP) | 3 or more | the groups that the matrix leaves unqualified | as Shamir |

For 2 and 3, no two of these groups together may hold all players (this is what Q2 means). `Setup.x` stops with `Not Q2 Access Structure` otherwise.

Within this limit the players may do anything, also send wrong messages (active security). The run then stops with an error (security with abort). Older releases miss some of the checks, so always use the newest one (see *Security* in [CHANGES.md](../CHANGES.md)). This means:
- **No guaranteed output.** One player can stop a run at any time, by cheating or by going offline. All players must stay connected, also with Shamir.
- **No fairness.** A cheater can see the result first and stop the run before the others have it.
- **Above the limit there is no protection.** With Shamir, `t + 1` players together can read every secret, and nobody notices.
- **Not covered at all:** a player who enters a false input, and what the result itself tells about the inputs.

A player here is an independent party. Players on one machine, or under one administrator, count as one.

## Players, threshold and prime
- **Two parties, or no majority you trust:** full threshold. Its offline phase uses homomorphic encryption and is much slower.
- **Three or more parties, most of them honest:** Shamir with the largest `t`: 1 of 3, 2 of 5. Replicated and Q2 are for special groups, for example "player 0 alone, or any two of the others, may not learn anything".
- **Prime:** about 128 bits. For full threshold, enter the number of bits and `Setup.x` finds a prime. For the others you enter the prime. It is not secret, so the one of test set 1 is fine: `340282366920938463463374607431768211507`. `Setup.x` does not check that your number is prime: run `openssl prime <number>` first. The image takes primes up to 192 bits; for more, raise `MAX_GFP` in `CONFIG`.

### Statistical security
Many steps open a secret value under a random mask. With `s` bits of statistical security, one such opening tells something with a chance of at most about 1 in 2<sup>s</sup>. The compiler takes its default from the prime in `Data/SharingData.txt` (`Compiler/program.py`) and prints it:

| Prime | Size of a `sint` in comparisons | Statistical security |
|---|---|---|
| under 48 bits | 24 bits | **6 bits: for tests only** |
| 48 to 87 bits | 32 bits | 30 bits |
| 88 bits or more | 64 bits | 40 bits |

To raise it, put `program.set_security(60)` at the start of the program. Size and security together must fit in the prime: with 64 bits and the prime above, 60 works, and 80 stops the compiler with `Inadequate bit length 129 for prime, program requires 147 bits`. `sfix` and `sfloat` do not follow this setting: they use 40 for every prime (`kappa` in `Compiler/types.py`).

The runtime has its own numbers in `src/config.h`. The lowest one counts, so with the defaults and a prime of 88 bits or more the whole system has 40 bits. Do not lower them:

| Name | Bits | Used for |
|---|---|---|
| `sacrifice_stat_sec` | 80 | checks of triples, squares and bits |
| `macs_stat_sec` | 80 | MACs, full threshold: one per value with a prime over 80 bits, three with 32 bits |
| `ZK_sound_sec`, `ZK_ZK_sec`, `DD_stat_sec` | 128, 80, 80 | proofs and decryption, full threshold |
| `comp_sec` | 128 | strength of the homomorphic encryption |
| `modp_stat_sec` | 64 | random values modulo the prime |
| `open_check_gap` | 0, not bits | every opened value is checked before the program uses it, see [revealing-values.md](revealing-values.md) |
| `OT_stat_sec`, `daBits_stat_sec`, `SP2017_stat_sec`, `conv_stat_sec` | 40 | AND triples, daBits, mod-2 triples, conversions from `sint` to `sregint` |

## Test mode
These switches in `src/config.h` are for tests. **All are 1 by default, and one of them at 1 is enough to make a build unsafe:**

| Switch | What it does at 1 |
|---|---|
| `return_triple_zero` | multiplications use zero triples, so they open both secret factors |
| `return_share_zero` | bounded randomness (`SRAND`) is zero; matrix triples are zero when none are loaded |
| `return_dabit_zero` | daBits are zero, so what they should mask is open |
| `reuse_circuit_zero` | one garbled circuit is used again and again |
| `return_dpf_zero` | secret indexes of [DPFs](dpf.md) are opened without a mask |
| `ignore_share_db_count` | loaded matrix triples, bounded randomness and garbled circuits stay in the database and are used again |
| `ignore_dabit_db_count` | the same for loaded daBits |
| `ignore_triple_db_count` | the same for loaded triples |

### The strict image
This command sets all eight to 0. Run it in the folder of the repository:
```bash
docker build --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dreturn_triple_zero=0 -Dreturn_dabit_zero=0 -Dignore_share_db_count=0 -Dignore_dabit_db_count=0 -Dignore_triple_db_count=0 -Dreuse_circuit_zero=0 -Dreturn_dpf_zero=0" -t fanng-mpc:strict .
```
The image keeps the flags, so a later `compile.sh` in the container uses them too. Without Docker, set the eight to 0 in `src/config.h`; flags given once in `EXTRA_FLAGS` are gone at the next `compile.sh`, which then rebuilds the runtime with the test switches.

**What a test build prints.** When a player starts:
```
WARNING: TEST MODE: this build uses zeros, repeated circuits and public DPF keys instead of secret random material (src/config.h). It is for testing speed and correctness: nothing is private.
```
and, if the run used material, at its end:
```
This test build uses zeros or repeated circuits in some places, which are not counted: a real run can need more
```
Both look only at the first five switches of the table. `-mode offline` and `-mode online` check all eight and refuse to run. A test set loaded with `FANNG_SET` prints `its keys and certificates are public (in git)`, also in the strict image.

Three more things make a run unsafe:
- The last two lines of `Data/NetworkData.txt` ask for a fake offline phase and fake checks. `Setup.x` writes `0` and `0`; keep them.
- `-mock-material` accepts material that protects nothing.
- `DETERMINISTIC` in the `FLAGS` of `CONFIG` takes away all randomness.

## Your own certificates and keys
The keys in `Auto-Test-Data` are public, also the one of the root certificate: anyone can pose as a player. Never start from a test set; make everything new. The commands below set up three players with Shamir sharing. Each person opens a shell in the strict image, on their own machine:
```bash
docker run --rm -it -p 10.0.0.1:5000:5000 \
  -v fanng-certs:/opt/fanng/Cert-Store -v fanng-data:/opt/fanng/Data fanng-mpc:strict
```
This line is for player 0. Player i puts its own address, and 5000 + i two times: player 1 for example `-p 10.0.0.2:5001:5001`. The address must be one that the other players reach. **Name it always:** `-p 5000:5000` opens the port on every network of the machine, and Docker can pass by a firewall such as `ufw`.

The two volumes keep the files when the container ends. In every shell, first:
```bash
umask 077                                    # new files are readable by you only
export OPENSSL_CONF=/etc/ssl/openssl.cnf     # the image's openssl has no settings file of its own
```

**1. Root certificate.** One person makes it, for this group of players only:
```bash
cd /opt/fanng/Cert-Store
openssl genrsa -out RootCA.key 4096
openssl req -new -x509 -sha256 -days 1826 -subj "/CN=RootCA" -key RootCA.key -out RootCA.crt
```

**2. Player certificates.** Each player makes a key and a request, here player 0. The name after `CN=` must be different for every player and have no spaces:
```bash
cd /opt/fanng/Cert-Store
openssl genrsa -out Player0.key 3072
openssl req -new -sha256 -subj "/CN=player0" -key Player0.key -out Player0.csr
```
The owner of the root certificate checks who sent the request, and signs it with a new serial number each time:
```bash
openssl x509 -req -sha256 -days 1000 -in Player0.csr -CA RootCA.crt -CAkey RootCA.key -set_serial 1 -out Player0.crt
```
To send a request or a certificate to somebody else, copy it out of the container and in again, from a second shell on the same machine. `docker ps` shows the name of the container. **Never send a `.key` file.**
```bash
docker cp <container>:/opt/fanng/Cert-Store/Player0.csr .
docker cp Player0.crt <container>:/opt/fanng/Cert-Store/
```

**3. Set-up.** It needs the certificates (`.crt`) of all players, but no key. The answers are given in one line. Without them, `Setup.x` asks:
```bash
cd /opt/fanng
# name of the root certificate, number of players, then address and certificate of each player
printf '%s\n' RootCA 3 10.0.0.1 Player0.crt 10.0.0.2 Player1.crt 10.0.0.3 Player2.crt | ./Setup.x 1
# 1 = Shamir, the prime, the threshold
printf '%s\n' 1 340282366920938463463374607431768211507 1 | ./Setup.x 2
# circuit for changes from sint to sregint, for primes over 64 bits
./Setup.x 3
```
The last command took about 25 minutes in our test. Its result depends only on the prime: for the prime above you can copy `Auto-Test-Data/1/ConversionCircuit-LSSS_to_GC.txt` to `Data/` instead.

With Shamir, Replicated and Q2 this makes no secrets. Every player can run it and compare the files with `sha256sum Data/NetworkData.txt Data/Sharing*.txt`: they must be equal.

**Full threshold** makes secret keys in the second command (0 = full threshold, 0 = find a prime, 128 bits):
```bash
printf '%s\n' 0 0 128 | ./Setup.x 2
```
One machine then holds the keys of **all** players: the MAC key and the decryption key. Whoever reads them can break every later run. Do it on a machine that all players trust, without a network (`--network none`). Give each player only their own files, then delete the volume. `PlayerKeyGen.x` makes the keys without such a machine: the players compute them with MPC, for primes up to 128 bits. It is experimental, and took 2 hours 45 minutes for two players and a 128-bit prime, see [keygen.md](keygen.md).

**4. Storage.** Each player writes its own file, also when the program stores nothing: without it `Player.x` stops with `File Error : Data/StorageConfig-P0.txt`. Here player 0, with files in a folder of its own:
```bash
mkdir -p ~/material-0     # put it on a volume if the material must outlive the container
printf '%s\n' Storage_type=FileSystem File_system_storage_directory=$HOME/material-0 > Data/StorageConfig-P0.txt
```
For MySQL, see [storage-config-file.md](storage-config-file.md).

Player i listens on port 5000 + i (`-pnb` changes the 5000). Open it only to the addresses of the other players.

**5. Run a program.** All players compile the same program, here the tutorial, and start at about the same time. Player 0:
```bash
./compile.sh Programs/tutorial
./Player.x 0 Programs/tutorial
```
The others write their own number in place of the 0. It worked if every player ends with `End of prog`, and the results `expected ..., got ...` of player 0 are equal. A player waits for the others to start. If nothing happens, check the addresses in `Data/NetworkData.txt` and the ports.

We tested steps 1 to 5 with three containers on one server that reach each other only through the published ports, not on separate machines.

**After a run that failed** on a set with MACs or OT, `Player.x` refuses the old keys in every mode: a failed check can reveal them. Every player then makes new ones on its own machine, here player 0, and deletes what was stored under the old ones:
```bash
python2 Scripts/install-mac-key.py 0 --new
```
The next run starts with `-memory empty`. All steps: [offline-online.md](offline-online.md#new-keys-after-a-failed-run).

### The files of an older version
If you upgrade, take your saved folders in place of steps 1 to 3. This copies them to the two volumes, so that the user of the image can read them. `/home/me/saved` is the folder that holds `Data/` and `Cert-Store/`, written as a full path:
```bash
docker run --rm -u 0 -v fanng-certs:/opt/fanng/Cert-Store -v fanng-data:/opt/fanng/Data -v /home/me/saved:/old:ro \
  --entrypoint sh fanng-mpc:strict -c 'cp -R /old/Cert-Store /old/Data /opt/fanng/ && chown -R fanng: /opt/fanng/Cert-Store /opt/fanng/Data'
```
Do not set `FANNG_SET` when you start the container: it loads a test set.

### Who gets which file

| File | Who |
|---|---|
| `Cert-Store/RootCA.key` | only the person who signs; keep it offline |
| `Cert-Store/RootCA.crt`, `Cert-Store/Player*.crt` | every player |
| `Cert-Store/Player<i>.key` | only player i |
| `Data/NetworkData.txt`, `Data/SharingData.txt`, `Data/ConversionCircuit-LSSS_to_GC.txt`, and `Data/SharingData2.txt` if there is one | every player |
| `Data/MKey-<i>.key`, with full threshold also `Data/FHE-Key-<i>.key` | only player i |
| `Data/choicebits-P<i>`, if `Setup.x` said `We will be using an HSS based Mod2 engine` | only player i. It starts empty, or is missing, and the first run fills it |
| `Data/MacBinding-<i>`, `Data/MaterialKey-<i>.*`, `Data/Memory-P<i>` | only player i. The runs make them: keep them with the keys, see [keys-between-runs.md](keys-between-runs.md) |
| `Data/StorageConfig-P<i>.txt` | only player i: it can hold a password, see [storage-config-file.md](storage-config-file.md) |

## MySQL
The databases hold shares, garbled circuits and other secret material. Setting up: [database-setup.md](database-setup.md).
- One database server per player, on that player's machine. The compose file puts all players in one database: for tests only.
- Do not publish the port. The compose file does not.
- Choose your own password, and do not let the players connect as `root`. This account, here for player 0, is enough for [offline and online runs](offline-online.md), which are still experimental:
```sql
CREATE USER 'player0'@'%' IDENTIFIED BY '<password>';
GRANT SELECT, INSERT, UPDATE, DELETE, LOCK TABLES ON `mpclib-database-0`.* TO 'player0'@'%';
```
- Encrypt the disk. Make no copies, backups or snapshots of the material, and never restore one: material that is used twice reveals private values. The rules are in [offline-online.md](offline-online.md#rules-that-keep-it-safe), also for storage in files.

## Material from the converter
Matrix triples come from dealers, through the [converter](converter.md#matrix-triples-and-the-converter). **You trust these dealers as a group.** Together they know the triples and the MAC key. If all of them work with one player, they can read the other player's data, and the players do not check that a triple is right. So choose dealers that are independent of each other and of the players. `Scripts/mock-converter.py` and `Scripts/mock-dealers.py` make everything in one process: for tests only.

## Values must stay in range
Comparisons, truncation and fixed-point numbers work only for values of a certain size: by default 64 bits with sign for `sint`, and for `sfix` 41 bits, 20 of them after the point, so numbers between -2<sup>20</sup> and 2<sup>20</sup>. **For `sint` and `sfix` nothing checks this.** A value outside gives a wrong result without an error: `sint(2**70) < 7` gave -63, and `sfix(2**15) * sfix(2**15)` gave 0. It can also reveal something, as the masks are made for values in range, see [revealing-values.md](revealing-values.md#what-no-check-finds-values-out-of-range).

Work out the largest value of every step before you use real data, also inside sums and products. A cheating player can enter a value outside the range on purpose.

## Checklist
1. Every player is an independent party, on its own machine.
2. The sharing and `t` fit the number of players that may work together.
3. The prime has about 128 bits, and the compiler prints a statistical security of at least 40.
4. You use the newest release, and the image is the strict one: no `TEST MODE` line, and all eight switches are 0.
5. The start prints no line about a test set, and `Data/NetworkData.txt` ends with `0` and `0`.
6. Root certificate, player certificates and keys are new. Each private key is only with its owner.
7. Full threshold: the keys come from `PlayerKeyGen.x`, or `Setup.x` ran on a machine that all trust and its files are deleted there.
8. Each port is open only to the other players.
9. Each player has its own storage and password. The disk is encrypted, and nothing is backed up.
10. Dealers, if you use them, are independent parties, not the mock ones.
11. The largest value of every step is in range.
12. After a failed run on a set with MACs or OT, all players make new keys.

## The test sets
`Auto-Test-Data/<n>` holds a complete set-up for tests; load it with `FANNG_SET=<n>`. **Its keys are public.** The table is made from `SharingData.txt` and `NetworkData.txt` of each set. "OT" says whether bits and circuits use oblivious transfer: such sets have no `SharingData2.txt`, and [other offline options](offline-online.md#how-much-is-made).

| Set | Sharing | Players | May cheat together | Prime | OT | Good for |
|---|---|---|---|---|---|---|
| 1 | Shamir | 3 | any 1 | 129 bits | no | first tests, the demo, case C1: starts in seconds |
| 2, 3 | Replicated | 3 | any 1 | 129 bits | no | the same with replicated shares; 2 makes triples with the Maurer method, 3 with the reduced one |
| 4, 5 | Q2 matrix | 3 | any 1 | 129 bits | yes | the sharing of set 1 and of set 2, given as a matrix |
| 6 | Shamir | 4 | any 1 | 129 bits | no | four players |
| 7, 8 | Replicated | 4 | any 1 | 129 bits | no | four players, Maurer and reduced |
| 9, 10 | Replicated | 4 | 0 alone, or two of 1, 2, 3 | 129 bits | no | groups instead of a threshold, given as the ones that may not learn anything; Maurer and reduced |
| 11, 12 | Replicated | 4 | as 9 | 129 bits | no | the same, given as the groups that may open a value; Maurer and reduced |
| 13, 14, 17 | Q2 matrix | 4 | any 1 | 128 bits | yes | matrices with 1, 3 and 6 shares per player |
| 15 | Q2 matrix | 4 | 0 alone, 1 and 2, or 2 and 3 | 128 bits | yes | players with different numbers of shares |
| 16 | Q2 matrix | 4 | as 9 | 128 bits | yes | a matrix that `Setup.x` had to extend |
| 18 | Full threshold | 2 | any 1 | 128 bits | yes | the setting of the paper, cases C2 to C5 and C7 to C11 |
| 19 | Full threshold | 3 | any 2 | 128 bits | yes | full threshold with three players |
| 20, 21 | Full threshold | 2, 3 | all but one | 32 bits | yes | small primes: 6 bits of statistical security, three MACs per value |
| 22 | Shamir | 5 | any 2 | 129 bits | no | a threshold over 1 |
| 23 | Replicated | 5 | any 2 | 129 bits | no | the same, 6 shares per player, Maurer |
| 24 | Replicated | 5 | any 1 | 129 bits | no | 4 shares per player, reduced |
| 25 | Shamir | 10 | any 4 | 129 bits | yes | many players |
| 26, 27 | Shamir, Replicated | 3 | any 1 | 32 bits | no | small primes: 6 bits of statistical security |
