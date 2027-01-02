#!/bin/bash
# Portably find the directory containing this script.
HERE=$(cd `dirname $0`; pwd)
# Assuming it lives in Scripts/, set ROOT to the root directory of the
# project.
ROOT=$HERE/..
export NEW_KEYS=1 # see run-common.sh

for test in test_OGC_LOADGC_EGC test_OGC_LOADGC_EGC_float test_gc_gen; do
	$ROOT/compile.sh -O1 Programs/$test || exit 1
  Scripts/run-checked.sh Programs/$test || exit 1
done

if [ "$(sed -n 2p Data/NetworkData.txt)" = 2 ]; then # DPFs are for two players
  $ROOT/compile.sh Programs/test_dpf || exit 1
  Scripts/run-checked.sh Programs/test_dpf || exit 1
  grep -aq 'DPF: 0 wrong of [1-9]' Scripts/logs/0 || { echo "FAIL test_dpf: no result"; exit 1; }
fi
