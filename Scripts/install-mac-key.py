#!/usr/bin/env python
# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
#
# Replaces a player's share of the MAC key (Data/MKey-<i>.key). It never prints a share. Two ways:
#
#   python2 Scripts/install-mac-key.py <player> --new
#       A new random share, for after a run that did not end cleanly.
#
#   python2 Scripts/install-mac-key.py <player> [--replace] < share.txt
#       The share of the dealers' MAC key, one whole number from standard input. The converter writes shares in
#       (-p/2, p/2]; FANNG needs [0, p). --replace is needed when there is another key. Only for sets with one MAC key.
#
# A new key also deletes Data/MacBinding-<i>, the encrypted MAC keys that all runs with the old key shared. So all players
# need a new key, not only one: the next run proves and keeps the new ones.
# Both --new and --replace also empty Data/choicebits-P<i>, on sets that have it: the next run makes new choice bits.
# Material made under the old keys cannot be used any more. Runs with Python 2 (inside the image) and Python 3.
from __future__ import print_function

import binascii
import fcntl
import os
import sys


def read_numbers(path):
    if not os.path.exists(path):
        return []
    with open(path) as f:
        return f.read().split()


def install(path, text):
    """Writes the whole file or nothing."""
    new = path + '.new'
    if os.path.exists(new):
        os.remove(new)
    fd = os.open(new, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, 'w') as f:
        f.write(text)
        f.flush()
        os.fsync(f.fileno())
    os.rename(new, path)


def empty_choicebits(choicebits):
    if os.path.exists(choicebits):
        install(choicebits, '')
        print('%s: emptied, the next run makes new choice bits' % choicebits)


def install_key(player, path, text):
    """First the binding: when this stops half way, the old key has none and the players see that it is missing."""
    binding = 'Data/MacBinding-%d' % player
    if os.path.exists(binding):
        os.remove(binding)
        print('%s: deleted, the next run makes it again. All players need a new key' % binding)
    install(path, text)


def delete_old():
    print('Delete what was stored under the old keys: rows of the table share, batches and other stored material '
          '(MD-Files/offline-online.md, "New keys after a failed run")')


def mac_keys(sharing):
    """How many MAC keys the set has, from the words of Data/SharingData.txt. Some sets have several; only full
    threshold sets (type 0) have any, and there the number is the last word but one (src/LSSS/ShareData.cpp)."""
    return int(sharing[-2]) if sharing[1] == '0' else 0


def new_keys(player, path, choicebits, p, keys):
    if not keys and not os.path.exists(choicebits):
        sys.exit('this set has no MAC keys and there is no %s: nothing to replace' % choicebits)
    if keys:
        install_key(player, path, ' '.join('%d' % (int(binascii.hexlify(os.urandom(p.bit_length() // 8 + 17)), 16) % p) for _ in range(keys)) + '\n')
        print('%s: new share' % path)
    empty_choicebits(choicebits)
    delete_old()


def main():
    options = [a for a in sys.argv[1:] if a.startswith('--')]
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if len(args) != 1 or not args[0].isdigit() or options not in ([], ['--replace'], ['--new']):
        sys.exit('usage: install-mac-key.py <player> --new, or install-mac-key.py <player> [--replace] < share')
    player = int(args[0])
    path = 'Data/MKey-%d.key' % player
    choicebits = 'Data/choicebits-P%d' % player
    with open('Data/SharingData.txt') as f:
        sharing = f.read().split()
    p, keys = int(sharing[0]), mac_keys(sharing)
    lock = os.open('Data/MaterialKey-%d.lock' % player, os.O_WRONLY | os.O_CREAT, 0o600)  # Player.x holds it while it runs
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except (IOError, OSError):
        sys.exit('a run of this player uses the keys in Data/: wait until it ends')
    if options == ['--new']:
        new_keys(player, path, choicebits, p, keys)
        return
    if keys != 1:
        sys.exit('this set has %d MAC keys, and this installs exactly one: nothing was changed' % keys)
    try:
        share = int(sys.stdin.read())
    except ValueError:
        sys.exit('standard input is not one whole number')  # without the traceback, which would show it
    if not -p < share < p:
        sys.exit('the share does not fit the prime in Data/SharingData.txt')
    text = '%d\n' % (share % p)
    old = read_numbers(path)
    if old == text.split():
        print('%s already holds this key' % path)
        return
    if old and '--replace' not in options:
        sys.exit('%s holds another key: use --replace if nothing made under it is needed any more' % path)
    if options:
        empty_choicebits(choicebits)  # first: when this stops half way, the old share is still there and is replaced next time
    install_key(player, path, text)
    print('%s installed' % path)
    if options:
        delete_old()


if __name__ == '__main__':
    main()
