#!/usr/bin/env python3
# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
#
# The parts of Scripts/demo-lenet.sh outside MPC. The environment variable LENET selects the network,
# full or small. All numbers are integers in units of 2^-12, as the players use them.
#   lenet-demo.py picture <png or jpg> <text file>     the input of player 0
#   lenet-demo.py weights <weights file> <text file>   the input of player 1
#   lenet-demo.py check <picture text> <weights text> <log of player 0>
#       runs the same network in plain Python and compares the ten scores. Exit code 1 when they differ too much
#   lenet-demo.py describe                             says which network runs
#   lenet-demo.py pack <LenetData/Parameters/Default-parameters> <weights file>
#       makes the weights file from what pytorch-implementations/Lenet/LeNet_jupiter.ipynb writes after the training
import importlib.util
import os
import re
import sys

import numpy as np

ONE = 4096
P = 170141183460469231731687303715887185921  # the prime of test set 18
# Each truncation in MPC can be off by one unit, at random. In a simulation of that on the 10,000 test pictures of MNIST,
# no score was off by more than 7.6 units in the full network and 11.7 in the small one.
TOLERANCE = 16
spec = importlib.util.spec_from_file_location('lib', os.path.join(os.path.dirname(os.path.abspath(__file__)), '../Compiler/offline_triple_lib.py'))
lib = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lib)
LAYERS = lib.TRIPLE_TYPES.LENET[os.environ.get('LENET', 'full')]
SIDE = LAYERS[0].convolution[0]  # of the picture
# The order of Programs/demo_lenet: kernels [output][input][row][column], connected layers [input][output], biases
SHAPES = [(c[5], c[2], c[3], c[4]) for c in (t.convolution for t in LAYERS[:3])] + \
         [(t.rows_B, t.columns_B) for t in LAYERS[3:]] + [(t.columns_C,) for t in LAYERS]
NAMES = ['feature_extractor.0', 'feature_extractor.3', 'feature_extractor.6', 'classifier.0', 'classifier.2']


def read_picture(path):
    """Grey, white on black as in MNIST, square, and in the size of the network."""
    from PIL import Image, ImageOps
    with Image.open(path) as im:
        grey = ImageOps.exif_transpose(im).convert('L')
    edge = np.concatenate([np.asarray(grey)[i] for i in (0, -1)] + [np.asarray(grey)[:, i] for i in (0, -1)])
    if edge.mean() > 127:
        grey = ImageOps.invert(grey)
        edge = 255 - edge
    square = Image.new('L', (max(grey.size),) * 2, int(np.median(edge)))
    square.paste(grey, tuple((square.size[0] - n) // 2 for n in grey.size))
    return np.asarray(square.resize((SIDE, SIDE), Image.BILINEAR)) / 255


def split(values):
    """The weights and the biases, in units of 1."""
    values = np.asarray(values) / ONE
    ends = np.cumsum([int(np.prod(s)) for s in SHAPES])
    assert len(values) == ends[-1], 'the weights file has the wrong length'
    parts = [v.reshape(s) for v, s in zip(np.split(values, ends[:-1]), SHAPES)]
    return parts[:5], parts[5:]


def conv(x, kernels, bias):
    kh, kw = kernels.shape[2:]
    rows, cols = x.shape[1] - kh + 1, x.shape[2] - kw + 1
    return np.array([[[(x[:, i:i + kh, j:j + kw] * k).sum() + b for j in range(cols)] for i in range(rows)]
                     for k, b in zip(kernels, bias)])


def pool(x):
    return (x[:, ::2, ::2] + x[:, 1::2, ::2] + x[:, ::2, 1::2] + x[:, 1::2, 1::2]) / 4


def network(picture, weights, biases):
    x = pool(np.maximum(conv(picture.reshape(1, SIDE, SIDE), weights[0], biases[0]), 0))
    x = pool(np.maximum(conv(x, weights[1], biases[1]), 0))
    x = np.maximum(conv(x, weights[2], biases[2]), 0).ravel()
    return np.maximum(x @ weights[3] + biases[3], 0) @ weights[4] + biases[4]


def write(path, values):
    with open(path, 'w') as f:
        f.write(''.join('%d\n' % v for v in values))


def check(picture, weights, log):
    with open(log, errors='replace') as f:
        found = dict(re.findall(r'SCORE (\d)\s+(-?\d+)', f.read()))
    if len(found) != 10:
        sys.exit('The log of player 0 does not have ten scores')
    secret = [int(found[str(d)]) % P for d in range(10)]
    secret = [v - P if v > P // 2 else v for v in secret]
    plain = network(np.loadtxt(picture) / ONE, *split(np.loadtxt(weights))) * ONE
    print('digit  score in MPC  plain Python')
    for d in range(10):
        print('%5d  %12.4f  %12.4f' % (d, secret[d] / ONE, plain[d] / ONE))
    worst = max(abs(s - p) for s, p in zip(secret, plain))
    print('largest difference: %.4f (allowed: %.4f)' % (worst / ONE, TOLERANCE / ONE))
    if worst > TOLERANCE:
        sys.exit('FAIL: MPC and plain Python differ by more than the error of the fixed-point numbers')
    print('The digit is %d' % np.argmax(secret))


def pack(folder, out):
    def load(name, shape):
        return np.array(open('%s/P0-%s.txt' % (folder, name)).read().split(), float).reshape(shape)
    parts = [load(n + '.weight', s if len(s) == 4 else s[::-1]) for n, s in zip(NAMES, SHAPES)]
    parts = parts[:3] + [m.T for m in parts[3:]] + [load(n + '.bias', s) for n, s in zip(NAMES, SHAPES[5:])]
    values = np.rint(np.concatenate([m.ravel() for m in parts]) * ONE)
    assert abs(values).max() < 2 ** 15
    values.astype('<i2').tofile(out)


if __name__ == '__main__':
    what, args = sys.argv[1], sys.argv[2:]
    if what == 'picture':
        write(args[1], np.rint(read_picture(args[0]).ravel() * ONE))
    elif what == 'weights':
        write(args[1], np.fromfile(args[0], '<i2'))
    elif what == 'check':
        check(*args)
    elif what == 'describe':
        print('Network: %s LeNet, picture %d x %d, convolutions with %s outputs, fully connected layers with %s outputs, %d weights'
              % (os.environ.get('LENET', 'full'), SIDE, SIDE, ', '.join(str(s[0]) for s in SHAPES[:3]),
                 ', '.join(str(s[1]) for s in SHAPES[3:5]), sum(int(np.prod(s)) for s in SHAPES)))
    elif what == 'pack':
        pack(*args)
    else:
        sys.exit('unknown: ' + what)
