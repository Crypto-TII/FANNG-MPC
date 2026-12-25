#!/usr/bin/python2
# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
#
# Compares an example of MD-Files/mamba-language-guide.md with the page:
#   test-guide.py <program> <log of player 0>
# The code on the page must be the code in Programs/<program>, and the output below it must be in the log, in that
# order. Times and thread messages are skipped, and numbers may differ in the last digits (sfix rounds at random).
from __future__ import print_function
import re
import sys

PAGE = 'MD-Files/mamba-language-guide.md'
NUMBER = re.compile(r'-?\d+(?:\.\d+)?(?:e[+-]?\d+)?')


def same(expected, line):
    if NUMBER.sub('#', expected) != NUMBER.sub('#', line):
        return False
    pairs = zip(NUMBER.findall(expected), NUMBER.findall(line))
    return all(abs(float(a) - float(b)) <= 1e-4 * abs(float(a)) for a, b in pairs)


def main():
    program, log = sys.argv[1:]
    with open(PAGE) as f:
        blocks = re.findall(r'^```(\w*)\n(.*?)^```$', f.read(), re.S | re.M)
    with open('Programs/%s/%s.mpc' % (program, program)) as f:
        source = f.read()
    code = [i for i, (kind, text) in enumerate(blocks) if kind == 'python' and source.endswith(text)]
    if len(code) != 1:
        sys.exit('FAIL %s: its code is not on the page' % program)
    expected = next(text for kind, text in blocks[code[0]:] if kind == '').splitlines()
    expected = [l.strip() for l in expected if not re.match(r'\s*(\{"timer"|"time"|\}$)', l)]
    with open(log) as f:
        lines = iter([re.sub(r'<b\d+m\d+>', '', l).strip() for l in f])
    for want in expected:
        if not any(same(want, line) for line in lines):
            sys.exit('FAIL %s: this line of the page is not in the output, or not in this place: %s' % (program, want))
    print('ok %s: %d lines as on the page' % (program, len(expected)))


main()
