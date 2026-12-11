# #7 evidence: maia before any change (2026-12-11T05:22Z)

Read-only. The full raw output is kept off the repo, because it lists other people's work. This is the part we must restore.

| Item | Before |
|---|---|
| Host | Ubuntu 20.04.6, kernel 5.4, x86_64, 32 cores, 503 GB RAM, load 0.07 |
| CPU flags FANNG needs | aes, pclmulqdq, sse4_1, avx, bmi2, adx: all present |
| Disk | `/` 155 GB free (41% used); `/home` NFS, 4.3 TB free |
| Docker | 27.5.1; user `abdel` in group `docker` |
| Containers | 4: petalguard-studio (exited), loving_bose, buildx_buildkit_awesome_perlman0, nginx-proxy |
| Images | 15, none named `fanng*` |
| Builders | `default` only in our `buildx ls` (the `awesome_perlman` buildkit container belongs to another context) |
| Networks | bridge, host, nginx-proxy, none |
| Volumes | 6, none named `fanng*` |
| Build cache | 113 entries, 2.311 GB |
| `~/fanng-claude*` | none |

## Restore check (#10)

Everything named `fanng*` is removed: the image `fanng-claude:*`, the builder `fanng-claude-builder` and its state volume, the networks, and `~/fanng-claude-tmp`. Then the lists above must match. Default build cache is not used, because the build runs on its own builder.
