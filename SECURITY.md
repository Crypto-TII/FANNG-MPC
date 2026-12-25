# Security policy

## Which versions get fixes
Only the newest [release](https://github.com/Crypto-TII/FANNG-MPC/releases) gets security fixes. If you use an older one, upgrade. [CHANGES.md](CHANGES.md) lists the fixes of each release under *Security*, with who is affected and what to do.

## Report a weakness
Write to [fanng-mpc@tii.ae](mailto:fanng-mpc@tii.ae), or open an [issue](https://github.com/Crypto-TII/FANNG-MPC/issues).

## What to send
- The release or commit, and the `EXTRA_FLAGS` of the build.
- The set-up: number of players, sharing, threshold and size of the prime.
- What an attacker must control: one player, several players, the network or a storage.
- What the attacker gains: reads a private value, changes a result unnoticed, or stops a run without being a player.
- The steps or a small program that show it, with file names and lines if you know them.

Use test data only. Never send real keys, shares or passwords.

## What happens then
FANNG-MPC is research code with no fixed response time. We read the report and ask you if something is not clear. A fix comes with a new release, and [CHANGES.md](CHANGES.md) describes it under *Security*.

## What is known and not a weakness
- The default build and the Docker image are in test mode, and the keys in `Auto-Test-Data` are public. [security-settings.md](MD-Files/security-settings.md) says what to set before you use real data.
- A cheating player can stop a run. The protocols find cheating and stop; they do not guarantee a result.
- Attacks that need more cheating players than the chosen sharing allows.
