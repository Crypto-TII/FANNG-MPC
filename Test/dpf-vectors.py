# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
"""Makes the numbers in Test-DPF.cpp: the DPF of src/Offline/DPF.cpp written a second time, with AES from openssl.
Run: python Test/dpf-vectors.py"""

import binascii
import hashlib
import subprocess

P = 170141183460469231731687303715887185921  # the prime of test set 18, 128 bits
DELTA = 0x123456789abcdef0fedcba9876543210  # the MAC key
SEEDS = [bytearray(range(16)), bytearray(range(100, 116))]
CONV_BLOCKS = 2  # 128 + 128 bits per number


def number(block):
    """ bytes as a number, the lowest byte first """
    return int(binascii.hexlify(bytes(bytearray(reversed(bytearray(block))))), 16)


def block(x, size=16):
    return bytes(bytearray((x >> (8 * i)) & 255 for i in range(size)))


def hash_block(i, x):
    """ AES(x) xor x with the fixed key i """
    key = binascii.hexlify(hashlib.sha256(('FANNG-MPC DPF key %d' % i).encode()).digest()[:16]).decode()
    aes = subprocess.Popen(['openssl', 'enc', '-aes-128-ecb', '-nopad', '-K', key], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    return number(aes.communicate(block(x))[0]) ^ x


def half(seed, side):
    """ a child of a node: its seed and its control bit """
    x = hash_block(side, seed)
    return x & ~1, x & 1


def conv(seed):
    """ a number for the value and one for its MAC """
    return [sum(hash_block(2 + k * CONV_BLOCKS + b, seed) << (128 * b) for b in range(CONV_BLOCKS)) % P for k in (0, 1)]


def make_keys(r, n):
    seeds, control, words = [number(s) & ~1 for s in SEEDS], [0, 1], []
    for l in range(n):
        bit = (r >> (n - 1 - l)) & 1
        halves = [[half(s, side) for side in (0, 1)] for s in seeds]
        correct = halves[0][1 - bit][0] ^ halves[1][1 - bit][0]
        controls = [halves[0][side][1] ^ halves[1][side][1] ^ bit ^ side ^ 1 for side in (0, 1)]
        words.append((correct, controls))
        for i in (0, 1):
            s, t = halves[i][bit]
            seeds[i], control[i] = (s ^ correct, t ^ controls[bit]) if control[i] else (s, t)
    sign = -1 if control[1] else 1
    last = [sign * (y - a + b) % P for y, a, b in zip((1, DELTA), conv(seeds[0]), conv(seeds[1]))]
    return words, last


def tree(i, n, words, places):
    """ the leaves of player i at the given places """
    nodes = {0: (number(SEEDS[i]) & ~1, i)}
    for l in range(n):
        correct, controls = words[l]
        children = {}
        for c in set(v >> (n - 1 - l) for v in places):
            seed, control = nodes[c >> 1]
            s, t = half(seed, c & 1)
            children[c] = (s ^ correct, t ^ controls[c & 1]) if control else (s, t)
        nodes = children
    return nodes


def evaluate(i, n, words, last, places):
    leaves = tree(i, n, words, places)
    return [[(-1) ** i * (c + leaves[v][1] * w) % P for c, w in zip(conv(leaves[v][0]), last)] for v in places]


if __name__ == '__main__':
    for n, r in (1, 1), (3, 5), (8, 200):
        words, last = make_keys(r, n)
        places = list(range(2 ** n))
        shares = [evaluate(i, n, words, last, places) for i in (0, 1)]
        for v in places:
            value, mac = [(a + b) % P for a, b in zip(shares[0][v], shares[1][v])]
            assert (value, mac) == ((1, DELTA) if v == r else (0, 0))
        for i in (0, 1):
            data = b''.join(block(x) for pair in shares[i] for x in pair)
            print('  {%d, %d, %d, "%s"},' % (n, r, i, hashlib.sha256(data).hexdigest()))
    n, r = 20, 777777
    words, last = make_keys(r, n)
    places = [0, r - 1, r, r + 1, 2 ** n - 1]
    shares = [evaluate(i, n, words, last, places) for i in (0, 1)]
    for k, v in enumerate(places):
        assert (shares[0][k][0] + shares[1][k][0]) % P == int(v == r)
        for i in (0, 1):
            print('  {%d, %d, %d, "%d", "%d"},' % (r, v, i, shares[i][k][0], shares[i][k][1]))
