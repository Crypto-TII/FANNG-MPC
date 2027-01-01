#!/bin/bash
# Trains the network of LeNet_jupiter.ipynb and makes the weights file for Scripts/demo-lenet.sh. From the main folder:
#   docker run --rm -v "$PWD:/repo" python:3.8-bookworm /repo/pytorch-implementations/Lenet/Scripts/train-for-demo.sh full|small
# full runs the notebook as it is. small changes its sizes to those of TRIPLE_TYPES.LENET['small'] in
# Compiler/offline_triple_lib.py. The data is MNIST, from download-datasets.sh, and the random seed is fixed (42).
set -euo pipefail
network=${1:?full or small}
repo=$(cd "$(dirname "$0")/../../.." && pwd)
work=$(mktemp -d)
cp -r "$repo/pytorch-implementations" "$work"
cd "$work/pytorch-implementations"
[ -e Lenet/mnist_data/MNIST/raw/t10k-labels-idx1-ubyte ] || bash download-datasets.sh
cd Lenet
pip install -q torch==1.13.1+cpu torchvision==0.14.1+cpu --extra-index-url https://download.pytorch.org/whl/cpu
pip install -q numpy==1.23.2 matplotlib==3.6.3 ipython==7.23.1 nbconvert
jupyter nbconvert --to script LeNet_jupiter.ipynb --output LeNet_python
if [ "$network" = small ]; then
  change() { grep -q "$1" LeNet_python.py || { echo "the notebook does not have: $1" >&2; exit 1; }; sed -i "s/$1/$2/" LeNet_python.py; }
  change 'Resize((32, 32))' 'Resize((14, 14))'
  change 'in_channels=1, out_channels=6, kernel_size=5' 'in_channels=1, out_channels=5, kernel_size=3'
  change 'in_channels=6, out_channels=16, kernel_size=5' 'in_channels=5, out_channels=10, kernel_size=3'
  change 'in_channels=16, out_channels=120, kernel_size=5' 'in_channels=10, out_channels=40, kernel_size=2'
  change 'in_features=120, out_features=84' 'in_features=40, out_features=24'
  change 'in_features=84, out_features' 'in_features=24, out_features'
fi
# Few threads: the network is small, and more of them only wait for each other
MPLBACKEND=Agg OMP_NUM_THREADS=4 PYTHONUNBUFFERED=1 ipython3 LeNet_python.py | grep --line-buffered 'Epoch'
LENET=$network python3 "$repo/Scripts/lenet-demo.py" pack LenetData/Parameters/Default-parameters "$repo/Auto-Test-Data/lenet/weights-$network.i16"
