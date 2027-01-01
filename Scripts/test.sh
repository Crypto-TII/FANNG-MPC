#!/bin/bash

# Portably find the directory containing this script.
HERE=$(cd `dirname $0`; pwd)
# Assuming it lives in Scripts/, set ROOT to the root directory of the
# project.
ROOT=$HERE/..
# Now set the PYTHONPATH so we don't have to worry about the CWD
# whenever we invoke python scripts.
export PYTHONPATH=$ROOT:$PYTHONPATH
export NEW_KEYS=1 # see run-common.sh

# Unit tests: Scripts/test.sh unit (the C++ ones are built here: make does not build Test/)
unit_tests() {
    for t in Test-Serialization Test-Choicebits Test-Storage-Config Test-Material-Store Test-Broadcast; do
        make -s -C Test $t.x > /dev/null || exit 1
        ./Test/$t.x || { echo "FAIL $t"; exit 1; }
    done
    Scripts/test-install-mac-key.sh || exit 1
}

#Run SM tests
run_test() {
    test=$1
    optimizations=$2
    local_test=$3
    shift
    printf "\n\n\n\n\n\n\n\n\n\n"
    echo "$test"
    $ROOT/compile.sh $optimizations Programs/$test || exit 1
    rm -f Scripts/logs/*  # the players append to these logs
    Scripts/run-online.sh Programs/$test || exit 1
    # library tests check their own results and print FAILURE
    if grep -q FAILURE Scripts/logs/*; then grep FAILURE Scripts/logs/* | head; exit 1; fi
    if [ "$local_test" != "-l" ]
    then
      python2 Scripts/test-result.py $test_opts $test || exit 1
    fi
}

# Programs for a 32-bit prime: no sfix, float, math, sqrt and custom_array tests
TESTS_32="test_array test_stacks test_branch test_branching test_comparison test_count test_empty_tape test_flex test_for_range_multithread test_function test_idle_threads test_lib test_loop test_map_reduce test_mem_order test_new_threads test_threads test_vector test_all test_sbit"
# Programs for many players: none with a lot of threads
TESTS_N10="test_array test_stacks test_branch test_branching test_comparison test_empty_tape test_flex test_float test_floatingpoint test_float_sorting test_float_vector test_function test_lib test_loop test_mem_order test_sregint test_vector test_sfix test_sqrt test_custom_array test_all test_sbit"

if [ "$1" = unit ]; then
    unit_tests
elif [ "$1" = asm ]; then
    Scripts/test-asm.sh || exit 1
elif [ "$1" = 32 ]; then
    for t in ${2:-$TESTS_32}; do run_test $t; done
elif [ "$1" = n-10 ]; then
    ulimit -n 4096 # for 10 players
    for t in ${2:-$TESTS_N10 test_math}; do
        if [ $t = test_math ]; then run_test $t -O1; else run_test $t; fi
    done
elif test "$1"; then
    test=$1
    shift
    run_test $test $*
else
    unit_tests
    Scripts/test-asm.sh || exit 1
    for test in test_array test_branch test_branching test_comparison test_count test_empty_tape test_flex test_float test_floatingpoint test_float_sorting test_float_vector test_for_range_multithread test_function test_idle_threads test_lib test_loop test_map_reduce test_mem_order test_new_threads test_threads test_vector test_sfix test_sqrt test_custom_array test_fix_array test_all test_sbit test_stacks test_sregint test_matrix_equality test_compiler_paths; do
	    run_test $test
    done
    run_test test_math -O1
    for test in test_folding_lib test_sigmoid test_convolution test_convolution_sfix test_fc_layer test_fc_layer_sfix test_random_gc test_relu test_relu_parallel test_rabbit test_parallel_trunc test_workaround_open_huge_vectors test_lenet_reduced; do
	run_test $test -O3 -l
	  done
fi

