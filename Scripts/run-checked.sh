#!/bin/bash
# Runs a program with all players on this machine, as run-online.sh, and also fails on a wrong value:
# library tests check their own results, print FAILURE and still exit with 0.
# Usage, from the repository root: Scripts/run-checked.sh <program> ["<answers>"]
# With answers, every player reads them, as in run-online-interactive-with-answers.sh.
rm -f Scripts/logs/*  # the players append to these logs
PLAYER_ANSWERS=$2 Scripts/run-online.sh "$1" || exit 1
wrong=$(grep -a -d skip FAILURE Scripts/logs/*)  # other tests keep folders here
case $? in
  0) echo "$wrong" | head; echo "FAIL $1: wrong values"; exit 1 ;;
  1) ;;
  *) echo "FAIL $1: cannot read the logs of the players"; exit 1 ;;
esac
