#!/bin/bash
# #7 baseline: runs the unmodified Scripts/test.sh once per program (same list and options), so one failure does not hide the rest.
cd /opt/fanng
for t in Test-Serialization Test-Choicebits Test-GC_Storage; do
  if [ -x Test/$t.x ]; then ./Test/$t.x >/dev/null 2>&1 && echo "RESULT $t PASS" || echo "RESULT $t FAIL"; else echo "RESULT $t NOT-BUILT"; fi
done
run() { name=$1; shift; s=$(date +%s); Scripts/test.sh "$name" "$@" > "/tmp/out/$name.log" 2>&1; rc=$?; echo "RESULT $name $([ $rc = 0 ] && echo PASS || echo FAIL rc=$rc) $(( $(date +%s)-s ))s"; }
mkdir -p /tmp/out
for t in test_array test_branch test_branching test_comparison test_count test_empty_tape test_flex test_float test_floatingpoint test_float_sorting test_float_vector test_for_range_multithread test_function test_idle_threads test_lib test_loop test_map_reduce test_mem_order test_new_threads test_threads test_vector test_sfix test_sqrt test_custom_array test_fix_array test_all test_sbit test_stacks test_sregint test_matrix_equality; do run $t; done
run test_math -O1
for t in test_folding_lib test_sigmoid test_convolution test_convolution_sfix test_fc_layer test_fc_layer_sfix test_random_gc test_relu test_relu_parallel test_rabbit test_parallel_trunc test_workaround_open_huge_vectors; do run $t -O3 -l; done
sha256sum Programs/*/*.bc Programs/*/*.sch > /tmp/out/bytecode.sha256 2>/dev/null
echo BASELINE-DONE
