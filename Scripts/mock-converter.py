#!/usr/bin/env python
# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
#
# Mock of the FANNG-MPC-Converter for tests: writes valid convolution triples (C = conv(A, B))
# for two players into FANNG's `share` table, as SQL on standard output.
#
#   python Scripts/mock-converter.py --set Auto-Test-Data/18 --count 6 | mysql <database>
#
# Each value x is split into two additive shares mod p, and each player also gets a share of
# alpha * x, where alpha = MKey-0 + MKey-1 is the set's MAC key, or a fresh one with --new-key. Test data only:
# one program knows the whole MAC key, and the randomness is not meant for production.
# Runs with Python 2 (inside the image) and Python 3.
from __future__ import print_function

import argparse
import os
import random

# Triple types of Compiler/offline_triple_lib.py: id -> (h, w, s, kh, kw, s_). Stride 1, no padding.
TYPES = {777777: (5, 5, 2, 3, 3, 2), 777778: (5, 5, 2, 3, 3, 2), 777779: (4, 6, 2, 2, 3, 3)}
# Plain matrix products: id -> (rows of A, columns of A, columns of B)
PRODUCTS = {777770: (16, 16, 16), 777771: (128, 128, 16)}


def conv(a, b, h, w, s, kh, kw, s_):
    """C = transform_input_features(A) x transform_kernels(B), as in Compiler/matrix_lib.py."""
    wp, hp = w - kw + 1, h - kh + 1
    f = [[a[((j - (j // (kh * kw)) * kh * kw) // kw + i // wp) * w
            + ((j - (j // (kh * kw)) * kh * kw) % kw + i % wp)][j // (kh * kw)]
          for j in range(kw * kh * s)] for i in range(wp * hp)]
    k = [[b[i % (kh * kw)][j * s + i // (kh * kw)] for j in range(s_)] for i in range(kh * kw * s)]
    return [[sum(f[i][t] * k[t][j] for t in range(kh * kw * s)) for j in range(s_)]
            for i in range(wp * hp)]


def read_int(path):
    with open(path) as f:
        return int(f.read().split()[0])


def triple(p, dims, rng):
    if len(dims) == 3:
        rows, inner, columns = dims
        a = [[rng.randrange(p) for _ in range(inner)] for _ in range(rows)]
        b = [[rng.randrange(p) for _ in range(columns)] for _ in range(inner)]
        c = [[sum(x * y for x, y in zip(row, column)) for column in zip(*b)] for row in a]
        return [x % p for m in (a, b, c) for row in m for x in row]
    h, w, s, kh, kw, s_ = dims
    a = [[rng.randrange(p) for _ in range(s)] for _ in range(h * w)]
    b = [[rng.randrange(p) for _ in range(s * s_)] for _ in range(kh * kw)]
    c = conv(a, b, h, w, s, kh, kw, s_)
    return [x % p for m in (a, b, c) for row in m for x in row]


def shares(x, alpha, p, rng):
    x0, m0 = rng.randrange(p), rng.randrange(p)
    return [(x0, m0), ((x - x0) % p, (alpha * x - m0) % p)]


def new_key(p, folder, rng):
    """A random MAC key: writes each player's share to folder/MKey-<i>.key and returns the key."""
    parts = [rng.randrange(p) for _ in range(2)]
    for i, x in enumerate(parts):
        fd = os.open(os.path.join(folder, 'MKey-%d.key' % i), os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
        with os.fdopen(fd, 'w') as f:
            f.write('%d\n' % x)
    return sum(parts) % p


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--set', default='Auto-Test-Data/18', help='test set folder (SharingData.txt, MKey-*.key)')
    ap.add_argument('--count', type=int, default=6, help='triples per type')
    ap.add_argument('--types', default='777777,777778,777779',
                    help='also 777770 and 777771, for shuffles. 777770:5 makes five of this type, whatever --count says')
    ap.add_argument('--corrupt', action='store_true', help='add 1 to the first C of each type (negative test)')
    ap.add_argument('--new-key', metavar='FOLDER', help='use a fresh random MAC key and write its two shares there, for Scripts/install-mac-key.py')
    args = ap.parse_args()

    p = read_int(os.path.join(args.set, 'SharingData.txt'))
    alpha = new_key(p, args.new_key, random.SystemRandom()) if args.new_key else sum(read_int(os.path.join(args.set, 'MKey-%d.key' % i)) for i in (0, 1)) % p
    rng = random.SystemRandom()
    for name in args.types.split(','):
        t, _, count = name.partition(':')
        t, rows = int(t), []
        for n in range(int(count or args.count)):
            values = triple(p, PRODUCTS.get(t) or TYPES[t], rng)
            if args.corrupt and n == 0:
                values[-1] = (values[-1] + 1) % p
            rows += [shares(x, alpha, p, rng) for x in values]
        for player in (0, 1):
            print('INSERT INTO share (PLAYER, CHANNEL, SHARE, MAC_SHARE) VALUES')
            print(',\n'.join("(%d, %d, '%d', '%d')" % (player, t, r[player][0], r[player][1]) for r in rows) + ';')


if __name__ == '__main__':
    main()
