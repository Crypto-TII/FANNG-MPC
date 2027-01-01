# Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
#
# Checks the output of Test-Waksman.x against Compiler/permutation_lib.py (#103): the control bits must move every
# element to its place, and the permutations that are drawn must be uniform.

import collections
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from Compiler.permutation_lib import _waksman_network

seen = collections.Counter()
for line in sys.stdin:
    kind, first, second = line.split()
    if kind == 'bits':
        permutation = [int(x) for x in first.split(',')[:-1]]
        bits = second[1:]  # after a point, as one element has no bits
        n = len(permutation)
        data, used = range(n), 0
        for p, r, d, offset, m in _waksman_network(n):
            low = [i for i in range(n - d) if i & p == r][:m]
            assert offset == used and len(low) == m
            for bit, i in zip(bits[offset:], low):
                if bit == '1':
                    data[i], data[i + d] = data[i + d], data[i]
            used += m
        assert used == len(bits) and set(bits) <= set('01')
        # n log n - n + 1 switches for a power of 2 (Waksman), and ceil(log2 i) for each i up to n in general
        assert used == sum((i - 1).bit_length() for i in range(1, n + 1))
        assert all(data[place] == i for i, place in enumerate(permutation)), permutation
        seen[n] += 1
    else:
        n, draws = int(first), collections.Counter(second.split(',')[:-1])
        orders, total = math.factorial(n), sum(draws.values())
        assert all(sorted(x) == [str(i) for i in range(n)] for x in draws)
        chi = sum((draws[x] - total / float(orders)) ** 2 for x in draws) * orders / total
        chi += (orders - len(draws)) * total / float(orders)
        freedom = orders - 1
        print('%d draws of %d elements: chi-square %.1f, %d degrees of freedom' % (total, n, chi, freedom))
        assert chi < freedom + 7 * math.sqrt(2 * freedom) + 20  # a right generator fails less than once in a million
        seen['draws'] += 1
assert all(seen[n] == math.factorial(n) for n in range(1, 7)) and seen[1024] == 20 and seen['draws'] == 3, seen
print('PASS Waksman networks')
