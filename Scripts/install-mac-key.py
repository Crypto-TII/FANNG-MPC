#!/usr/bin/env python
# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
#
# Makes a player's share of the dealers' MAC key this player's MAC key (Data/MKey-<i>.key).
# Reads the share, one whole number, from standard input and never prints it:
#
#   python2 Scripts/install-mac-key.py <player> [--replace] < share.txt
#
# The converter writes shares in (-p/2, p/2]; FANNG needs [0, p). --replace is needed when there is another key:
# material made under that key cannot be used any more. Runs with Python 2 (inside the image) and Python 3.
from __future__ import print_function

import os
import sys


def main():
    args = [a for a in sys.argv[1:] if a != '--replace']
    if len(args) != 1 or not args[0].isdigit():
        sys.exit('usage: install-mac-key.py <player> [--replace] < share')
    path = 'Data/MKey-%d.key' % int(args[0])
    with open('Data/SharingData.txt') as f:
        p = int(f.read().split()[0])
    try:
        share = int(sys.stdin.read())
    except ValueError:
        sys.exit('standard input is not one whole number')  # without the traceback, which would show it
    if not -p < share < p:
        sys.exit('the share does not fit the prime in Data/SharingData.txt')
    text = '%d\n' % (share % p)
    if os.path.exists(path):
        with open(path) as f:
            old = f.read().split()
        if old == text.split():
            print('%s already holds this key' % path)
            return
        if old and '--replace' not in sys.argv:
            sys.exit('%s holds another key: use --replace if nothing made under it is needed any more' % path)
    new = path + '.new'
    if os.path.exists(new):
        os.remove(new)
    fd = os.open(new, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, 'w') as f:
        f.write(text)
        f.flush()
        os.fsync(f.fileno())
    os.rename(new, path)
    print('%s installed' % path)


if __name__ == '__main__':
    main()
