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

# C++ unit tests: Scripts/test.sh unit (built here: make does not build Test/)
# Not here: programs that need a database, print only, or are too heavy (Test-Adv-FHE, Test-Simplify)
unit_tests() {
    for t in Test-Serialization Test-Choicebits Test-Storage-Config Test-Material-Store Test-Broadcast \
             Test-Base-OT Test-Bounds Test-CBC-MAC Test-Circuit Test-Circuit-Sort Test-Convert Test-DPF Test-FHE Test-FHE-fixes Test-FP Test-GC-Fixes \
             Test-IO-Fixes Test-Memory Test-Merge Test-gf2n-bits Test-gfp Test-gfp-shift Test-modp-random; do
        make -s -j"$(nproc)" -C Test $t.x > /dev/null || { echo "FAIL $t: does not build"; exit 1; }
        ./Test/$t.x || { echo "FAIL $t"; exit 1; }
    done
    make -s -C Test Test-Waksman.x > /dev/null || { echo "FAIL Test-Waksman: does not build"; exit 1; }
    ./Test/Test-Waksman.x | python2 Test/check-waksman.py || { echo "FAIL Test-Waksman"; exit 1; }
    Scripts/test-install-mac-key.sh || exit 1
}

# A program that must stop with this message: run_stop_test <program> "<message>"
run_stop_test() {
    $ROOT/compile.sh Programs/$1 || exit 1
    if Scripts/run-checked.sh Programs/$1 || ! grep -aq "$2" Scripts/logs/* || grep -aq FAILURE Scripts/logs/*; then
      echo "FAIL $1: it did not stop with '$2'"
      exit 1
    fi
    echo "$1: stopped, as it must"
}

#Run SM tests
run_test() {
    test=$1
    optimizations=$2
    local_test=$3
    shift
    printf "\n\n\n\n\n\n\n\n\n\n"
    echo "$test"
    if [ "$test" = test_permutation_stop ]; then
      run_stop_test $test "not a permutation"
      return
    fi
    if [ "$test" = test_permutation_prime ]; then
      run_stop_test $test "compiled for another prime"
      return
    fi
    $ROOT/compile.sh $optimizations Programs/$test || exit 1
    Scripts/run-checked.sh Programs/$test || exit 1
    if [ "$local_test" != "-l" ]
    then
      python2 Scripts/test-result.py $test_opts $test || exit 1
    fi
}

# The examples of MD-Files/mamba-language-guide.md: Scripts/test.sh guide (test set 1). The players start as on the page
guide_tests() {
    players=$(sed -n 2p Data/NetworkData.txt)
    mkdir -p Scripts/logs
    for dir in Programs/guide_*; do
        name=${dir##*/}
        $ROOT/compile.sh $dir > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; echo "FAIL $name: compile"; exit 1; }
        rm -f Scripts/logs/*
        pids=()
        for ((i = 0; i < players; i++)); do
            input=$dir/input-P$i.txt
            [ -e $input ] || input=/dev/null
            ./Player.x $i $dir < $input > Scripts/logs/$i 2>&1 &
            pids+=($!)
        done
        for p in "${pids[@]}"; do wait $p || { grep -a "what()" Scripts/logs/*; echo "FAIL $name: run"; exit 1; }; done
        python2 Scripts/test-guide.py $name Scripts/logs/0 || exit 1
    done
}

# Programs for a 32-bit prime: no sfix, float, math, sqrt and custom_array tests
TESTS_32="test_array test_stacks test_branch test_branching test_comparison test_count test_empty_tape test_flex test_for_range_multithread test_function test_idle_threads test_lib test_loop test_map_reduce test_mem_order test_new_threads test_threads test_vector test_all test_sbit test_permutation_waksman test_permutation_matrix"
# Programs for many players: none with a lot of threads
TESTS_N10="test_array test_stacks test_branch test_branching test_comparison test_empty_tape test_flex test_float test_floatingpoint test_float_sorting test_float_vector test_function test_lib test_loop test_mem_order test_sregint test_vector test_sfix test_sqrt test_custom_array test_all test_sbit"

if [ "$1" = unit ]; then
    unit_tests
elif [ "$1" = asm ]; then
    Scripts/test-asm.sh || exit 1
elif [ "$1" = guide ]; then
    guide_tests
elif [ "$1" = 32 ]; then
    for t in ${2:-$TESTS_32}; do
        case $t in test_permutation_*) run_test $t -O3 -l ;; *) run_test $t ;; esac
    done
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
    guide_tests
    for test in test_sint_sbit test_matrix_address test_folding_lib test_sigmoid test_convolution test_convolution_sfix test_fc_layer test_fc_layer_sfix test_random_gc test_relu test_relu_parallel test_rabbit test_parallel_trunc test_workaround_open_huge_vectors test_lenet_reduced test_new_bytecodes test_sums test_copies test_permutation_lib test_permutation_waksman test_permutation_matrix test_permutation_reshare test_graph; do
	run_test $test -O3 -l
	  done
    run_test test_permutation_stop
    run_test test_permutation_prime
fi

