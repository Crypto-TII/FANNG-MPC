# #7 verification: same baseline after #7

Image `fanng-claude:e2`, built on maia from branch `feature/7-docker-architecture-cleanup-macos` with the #7 Dockerfile. Same runner as #7 ([scripts/baseline.sh](scripts/baseline.sh)), test set 1, `--network none`.

## Results per program (times removed)

```
IDENTICAL to #7: 31 pass, 12 fail, 3 not built
```

## Bytecode (.bc, .sch) against [7-baseline-bytecode.sha256](7-baseline-bytecode.sha256)

```
101,102c101,102
< 7414422d89ac72392e8cd336b04692f9392b915cb35e75d8aa7f69221917c637  Programs/test_relu/test_relu-0.bc
< 56bdf27ef0aa73fb83584c31fcd2a08f6f3d2b826c5fc5d6e529e71497b33432  Programs/test_relu_parallel/test_relu_parallel-0.bc
---
> 774c9d6cc017df47404bf0ceb35144a1e7530d4fbcf06a47c9e64315d2c6368a  Programs/test_relu/test_relu-0.bc
> 3cde48fa0c49ba3509bdd7c68887df952743f18c6f1c0e0e7eaebd5fb5c361db  Programs/test_relu_parallel/test_relu_parallel-0.bc
=> 137 of 139 identical
```

The two that differ are not caused by #7: these programs draw `numpy.random.randint` values (unseeded) at compile time (`Programs/test_relu/test_relu.mpc:148,185`, `Programs/test_relu_parallel/test_relu_parallel.mpc:85,123,177`). The unchanged #7 image gives a different `test_relu-0.bc` on every compile:

```
$ (fanng-claude:testmode, FANNG_SET=1) 3 x ./compile-new.sh -O3 Programs/test_relu; sha256sum
96af14c98a3406e3db75b5346fef5bed31bfad4cccd56d24eaeec88f6a673f53  Programs/test_relu/test_relu-0.bc
c20b97a8b18a7615927f49ef86abd3221edaa76b2e316a78928694c613a5dfc2  Programs/test_relu/test_relu-0.bc
677f96d60c87bb654a9f6c1a9ec1f23027075a0804fd1b9d4492b7183167a880  Programs/test_relu/test_relu-0.bc
```

## Build-level checks in the #7 image

```
$ cd src && EXTRA_FLAGS=-Dreturn_share_zero=0 make -n -B | grep -c -- -Dreturn_share_zero=0     (#7)
120
$ EXTRA_FLAGS=-Dreturn_share_zero=0 make -n -B progs | grep -c ...   (the way compile.sh calls make)
120
$ cargo build --release --locked --bin scasm --bin scale_repo_helper   (#7, smaller Cargo.lock)
#17 254.9     Finished release [optimized] target(s) in 31.62s
```

Not covered here: `Scripts/test_DB.sh` needs MySQL; it runs in #8 (#7's second proof).

## Third proof (`-DDETERMINISTIC` build)

Not needed for #7: no C++ source changed. #7 changed only preprocessor guards (its `g++ -E -dM` output is identical, so the compiled code is too), and #7 only Makefiles (identical `make -n -B`).
