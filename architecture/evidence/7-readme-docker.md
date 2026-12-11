# #7 evidence: the README's Docker commands

Each command in README "Run with Docker" and the run that proves it (all on maia, image built from this branch; the only difference is the image name `fanng-claude:e1` instead of `fanng-mpc:testmode`, so nothing on maia is left under a generic name).

| README command | Run | Result |
|---|---|---|
| `docker build -t fanng-mpc:testmode .` | Same Dockerfile, built with `docker buildx build --builder fanng-claude-builder --load` (a separate build engine, so maia's own build cache is untouched) | `BUILD-EXIT=0` ([#7](7-docker-image.md)) |
| `docker run --rm -e FANNG_SET=1 … Scripts/test.sh test_array` | Exactly this, on maia | exit 0; starts with the TEST MODE line; `test-result.py` passes. The three missing unit-test binaries print "No such file" first (see #7) |
| `docker compose --profile two-party up …` | Exactly this, with `-p fanng-claude-t15` | exit 0 ([#7](7-two-parties.md)) |
| `docker compose --profile db run --rm fanng ./Scripts/test_DB.sh` | Exactly this, with `-p fanng-claude-t14` | see [#8](8-mysql-suite.md) |

Single-container run, first and last lines:

```
$ docker run --rm --name fanng-claude-t16 -e FANNG_SET=1 fanng-claude:e1 Scripts/test.sh test_array; echo EXIT=$?
fanng: TEST MODE: zero triples/daBits/shares and reused garbled circuits (src/config.h). Not secure; never use with real data.
/opt/fanng/Scripts/test.sh: line 13: ./Test/Test-Serialization.x: No such file or directory
…
50 33
51 0
EXIT=0
```
