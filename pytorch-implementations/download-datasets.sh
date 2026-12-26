#!/bin/bash
# Downloads the datasets the notebooks use, from their public sources, checked against fixed checksums:
#   Lenet/mnist_data/MNIST/raw/         MNIST (the files torchvision downloads)
#   Pruned-Resnet/Pruned_Resnet_CNN/data/cifar10/   CIFAR-10 as PNG folders (fast.ai archive)
# The LeNet notebook can also fetch MNIST itself (download=True); processed/*.pt is a cache it builds.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

sha256() { if command -v sha256sum >/dev/null; then sha256sum "$@"; else shasum -a 256 "$@"; fi; }
fetch() {  # url file sha256
  curl -fsSL -o "$tmp/$2" "$1"
  echo "$3  $tmp/$2" | sha256 -c - >/dev/null || { echo "checksum mismatch: $2" >&2; exit 1; }
}

mnist="$here/Lenet/mnist_data/MNIST/raw"
mkdir -p "$mnist"
while read -r name sum; do
  fetch "https://ossci-datasets.s3.amazonaws.com/mnist/$name.gz" "$name.gz" "$sum"
  gunzip -c "$tmp/$name.gz" > "$mnist/$name"
done <<'EOF'
train-images-idx3-ubyte 440fcabf73cc546fa21475e81ea370265605f56be210a4024d2ca8f203523609
train-labels-idx1-ubyte 3552534a0a558bbed6aed32b30c495cca23d567ec52cac8be1a0730e8010255c
t10k-images-idx3-ubyte 8d422c7b0a1c1c79245a5bcf07fe86e33eeafee792b84584aec276f5a2dbc4e6
t10k-labels-idx1-ubyte f7ae60f92e00ec6debd23a6088c31dbd2371eca3ffa0defaefb259924204aec6
EOF
echo "MNIST: $mnist"

cifar="$here/Pruned-Resnet/Pruned_Resnet_CNN/data"
fetch https://s3.amazonaws.com/fast-ai-imageclas/cifar10.tgz cifar10.tgz 637c5814e11aefcb6ee76d5f59c67ddc8de7f5b5077502a195b0833d1e3e4441
mkdir -p "$cifar"
tar -xzf "$tmp/cifar10.tgz" -C "$cifar"
echo "CIFAR-10: $cifar/cifar10"
