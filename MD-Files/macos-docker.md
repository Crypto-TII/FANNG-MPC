# FANNG-MPC on a Mac (Docker Desktop)

**Does not work yet on Apple silicon** ([#9](https://github.com/Crypto-TII/FANNG-MPC/issues/9)): the image starts and compiles there, but the players stop at the end of a run with `Receiving error`. Use an x86-64 Linux machine. Intel Macs are not tested.

There is no native macOS build. On a Mac, FANNG-MPC runs in the same Linux image as on a server, through Docker Desktop. The image is built for x86-64 (`linux/amd64`); on Apple silicon it runs emulated, so timings there say nothing about real performance.

## 1. Docker Desktop settings

- **Apple silicon:** Settings → General → turn on **"Use Rosetta for x86_64/amd64 emulation on Apple Silicon"**. Without it, Docker Desktop emulates amd64 with QEMU, which is much slower.
- Settings → Resources: give the VM at least **16 GB of memory**. The three players of `test_array` used 11 GB.
- **Intel Mac:** nothing to change; the image runs natively.

`docker-compose.yml` already asks for `linux/amd64`. With plain `docker`, add `--platform linux/amd64` to `build` and `run`.

## 2. Check the CPU flags first (one minute)

The binaries are built with `-maes -mpclmul -msse4.1 -mavx -mbmi2`. If the emulated CPU lacks one of these, a binary can crash with `SIGILL` anywhere, because the compiler may use those instructions in any function. Check before the long build:

```bash
docker run --rm --platform linux/amd64 ubuntu:20.04 sh -c 'for f in aes pclmulqdq sse4_1 avx bmi2; do grep -qw $f /proc/cpuinfo && echo "$f yes" || echo "$f MISSING"; done'
```

The image runs the same check every time it starts and stops with `fanng: CPU lacks '<flag>'` if one is missing.

## 3. Build and run

These are the same commands as in the README, "Run with Docker":

```bash
docker build --platform linux/amd64 -t fanng-mpc:testmode .
docker run --rm --platform linux/amd64 -e FANNG_SET=1 fanng-mpc:testmode Scripts/test.sh test_array
```

## 4. If a flag is missing

1. With Rosetta on, turn it off and run the check again: QEMU emulates more instructions than Rosetta, more slowly.
2. If a flag is still missing, this Mac cannot run the image as built.
   - Only `bmi2` missing: a build without `-mbmi2` (set `ARCH` in `CONFIG.mine`) is possible, because the code has a plain fallback for it (`src/Math/mpn_routines.h`). The entry check then has to skip `bmi2` too.
   - `aes`, `pclmulqdq` or `avx` missing: no way round it. The code calls these instructions with no fallback (for example `src/Tools/avx_memcpy.h:20`).

## Tested on

| Mac | macOS | Docker Desktop | Emulation | Flag check | `test_array` |
|---|---|---|---|---|---|
| Apple M2 Max, 16 GB for Docker | 26.5 | 4.35.1 | Rosetta | all five yes | fails: `Receiving error` at the end of the run |
