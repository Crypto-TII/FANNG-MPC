# FANNG-MPC on a Mac (Docker Desktop)

**Works on Apple silicon with one extra build option, `-mno-bmi2`** ([#9](https://github.com/Crypto-TII/FANNG-MPC/issues/9)). Without it, the image builds and starts, but the players stop with `Hash Fail` or `Receiving error`. Good for learning and for writing programs; measure speed on an x86-64 machine. Intel Macs are not tested.

The short way, in the folder of the repository:
```bash
FANNG_EXTRA_FLAGS=-mno-bmi2 docker compose run --rm --build demo
```

There is no native macOS build. On a Mac, FANNG-MPC runs in the same Linux image as on a server, through Docker Desktop. The image is built for x86-64 (`linux/amd64`); on Apple silicon it runs emulated, so timings there say nothing about real performance.

## 1. Docker Desktop settings

- **Apple silicon:** Settings → General → turn on **"Use Rosetta for x86_64/amd64 emulation on Apple Silicon"**. Without it, Docker Desktop emulates amd64 with QEMU, which is much slower.
- Settings → Resources: give the VM at least **8 GB of memory**. The build runs one compiler per CPU.
- **Intel Mac:** nothing to change; the image runs natively.

`docker-compose.yml` already asks for `linux/amd64`. With plain `docker`, add `--platform linux/amd64` to `build` and `run`.

## 2. Check the CPU flags first (one minute)

The binaries are built with `-maes -mpclmul -msse4.1 -mavx -mbmi2`. If the emulated CPU lacks one of these, a binary can crash with `SIGILL` anywhere, because the compiler may use those instructions in any function. Check before the long build:

```bash
docker run --rm --platform linux/amd64 ubuntu:20.04 sh -c 'for f in aes pclmulqdq sse4_1 avx bmi2; do grep -qw $f /proc/cpuinfo && echo "$f yes" || echo "$f MISSING"; done'
```

The image runs the same check every time it starts and stops with `fanng: CPU lacks '<flag>'` if one is missing.

## 3. Build and run

These are the commands of the README, "Run with Docker", with the extra option:

```bash
docker build --platform linux/amd64 --build-arg EXTRA_FLAGS="-mno-bmi2" -t fanng-mpc:testmode .
docker run --rm --platform linux/amd64 -e FANNG_SET=1 fanng-mpc:testmode Scripts/test.sh test_array
```

For the [strict image](security-settings.md#the-strict-image), put `-mno-bmi2` behind the other flags in `EXTRA_FLAGS`. The image keeps the option, so a later `compile.sh` uses it too.

**Why.** BMI2 has a multiplication instruction that the code uses for numbers modulo the prime. With it, results are wrong under the emulation. `-mno-bmi2` uses the multiplication of the GMP library instead. We did not find out which part of the emulation is at fault.

## 4. If a flag is missing

1. With Rosetta on, turn it off and run the check again: QEMU emulates more instructions than Rosetta, more slowly.
2. If a flag is still missing, this Mac cannot run the image as built.
   - Only `bmi2` missing: the image cannot run either. The entry script, `Player.x` and `Setup.x` stop when one of the five flags is missing.
   - `aes`, `pclmulqdq`, `sse4_1` or `avx` missing: no way round it. The code calls these instructions with no fallback (for example `src/Tools/aes.h:35`).

## Tested on

| Mac | macOS | Docker Desktop | Emulation | Flag check | `test_array` |
|---|---|---|---|---|---|
| Apple M2 Max, 16 GB for Docker | 26.5 | 4.35.1 | Rosetta | all five yes | fails without the option; passes with `-mno-bmi2` |

With the option these passed too: the demo, `test_sfix`, `test_permutation_lib`, `test_lenet_reduced`, the examples of the language guide and the unit tests on set 1, and `test_array` on sets 18 (full threshold, 2.5 minutes) and 26. Not tried on a Mac: MySQL, the converter, the LeNet demo on a picture, and separate offline and online runs.
