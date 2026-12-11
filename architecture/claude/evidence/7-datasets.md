# #7 evidence: datasets out of the tree

## The sources hold the same files

```
cifar10.tgz (s3.amazonaws.com/fast-ai-imageclas) sha256 637c5814e11aefcb6ee76d5f59c67ddc8de7f5b5077502a195b0833d1e3e4441
MNIST *.gz (ossci-datasets.s3.amazonaws.com/mnist, the torchvision mirror): sha256 pinned in the script

$ bash download-datasets.sh   (a copy of the script, run in an empty scratch folder)
CIFAR: 60000 PNG files, sha256 list IDENTICAL to the repo's (diff -q, sorted paths)
MNIST: 4 raw files, sha256 IDENTICAL to the repo's
```

## What changed

- `pytorch-implementations/download-datasets.sh`: downloads both datasets into the folders the code reads (`./data/cifar10` in `Pruned_Resnet_CNN.py`; `root='mnist_data'` in the LeNet notebook), and refuses a file whose checksum differs.
- 60,006 files leave the index with `git rm --cached`: the 60,000 PNGs, 4 MNIST raw files, and 2 `processed/*.pt` caches that the LeNet notebook rebuilds (`download=True`). The local copies stay on disk, and history is unchanged (approved 2026-12-11).
- `.gitignore` ignores both dataset folders; the two step-by-step guides tell readers to run the script first.

Effect: a fresh clone no longer checks out ~340 MB of images. The objects stay in the history, so `.git` does not shrink; that would need a history rewrite, which is not planned.
