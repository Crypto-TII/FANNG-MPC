#!/bin/bash
# Checks Scripts/install-mac-key.py on copies of test sets: it writes as many MAC keys as the set has, or nothing.
set -u
cd "$(dirname "$0")/.."
script=$PWD/Scripts/install-mac-key.py sets=$PWD/Auto-Test-Data
python=$(command -v python2 || command -v python3)
dir=$(mktemp -d); trap 'rm -rf "$dir"' EXIT
fails=0
check() { if [ "$1" = 0 ]; then echo "ok: $2"; else echo "FAIL: $2"; cat "$dir/out"; fails=$((fails + 1)); fi; }
use_set() { rm -rf "$dir/Data"; mkdir "$dir/Data"; cp "$sets/$1/SharingData.txt" "$sets/$1/MKey-0.key" "$dir/Data/"; : > "$dir/Data/choicebits-P0"; }
install() { (cd "$dir" && "$python" "$script" 0 "$@") > "$dir/out" 2>&1; }
keys() { wc -w < "$dir/Data/MKey-0.key" | tr -d ' '; }

use_set 18 # one MAC key
echo 42 | install --replace && [ "$(cat "$dir/Data/MKey-0.key")" = 42 ]; check $? "one share for a set with one MAC key"
echo 43 | install; [ $? != 0 ] && [ "$(cat "$dir/Data/MKey-0.key")" = 42 ]; check $? "another key is not replaced without --replace"
install --new && [ "$(keys)" = 1 ]; check $? "--new writes one share"
for option in "" --replace; do
    use_set 21; echo 1 > "$dir/Data/choicebits-P0" # three MAC keys
    [ -n "$option" ] || : > "$dir/Data/MKey-0.key"
    cp "$dir/Data/MKey-0.key" "$dir/before"
    echo 42 | install $option
    [ $? != 0 ] && grep -q "has 3 MAC keys" "$dir/out" && cmp -s "$dir/before" "$dir/Data/MKey-0.key" && [ -s "$dir/Data/choicebits-P0" ]
    check $? "one share for a set with three MAC keys is refused ${option:-into an empty file}"
done
install --new && [ "$(keys)" = 3 ]; check $? "--new writes three shares"
use_set 1 # no MACs
echo 42 | install; [ $? != 0 ] && grep -q "has 0 MAC keys" "$dir/out" && [ "$(keys)" = 0 ]; check $? "a share for a set without MACs is refused"
exit $((fails > 0))
