#!/bin/bash
# Portably find the directory containing this script.
HERE=$(cd `dirname $0`; pwd)
# Assuming it lives in Scripts/, set ROOT to the root directory of the
# project.
ROOT=$HERE/..
export NEW_KEYS=1 # see run-common.sh

# Unit test that needs MySQL (the other unit tests run in Scripts/test.sh unit)
make -s -C Test Test-GC_Storage.x > /dev/null || exit 1
./Test/Test-GC_Storage.x || exit 1
make -s -C Test Test-Material-Store.x > /dev/null || exit 1
./Test/Test-Material-Store.x mysql || exit 1

# Run test_matrix_lib in a non interactive way
$ROOT/compile.sh -O3 Programs/test_matrix_lib || exit 1
./Scripts/run-online-interactive-with-answers.sh "o out.txt i out.txt" Programs/test_matrix_lib || exit 1
$ROOT/compile.sh -O3 Programs/test_IO_floats_and_negatives || exit 1
./Scripts/run-online-interactive-with-answers.sh "o out.txt i out.txt o out.txt i out.txt o out.txt i out.txt o out.txt i out.txt" Programs/test_IO_floats_and_negatives || exit 1

# test_matrix_triple_lib needs matrix triples in the database: docker/run-case.sh C2 runs it with mock ones.

# EXTRA_FLAGS overrides the test switches in src/config.h for this build only (make reads it from the environment).
# Run test_bounded_randomness_lib using full DB functionality.
sed -i 's/MySQL_insert_batch_size=100/MySQL_insert_batch_size=5000/' Data/StorageConfig-P*

EXTRA_FLAGS="-Dignore_share_db_count=0 -Dreturn_share_zero=0" $ROOT/compile.sh -O1 Programs/test_bounded_randomness_lib || exit 1
./Scripts/run-online.sh Programs/test_bounded_randomness_lib || exit 1

sed -i 's/MySQL_insert_batch_size=5000/MySQL_insert_batch_size=100/' Data/StorageConfig-P*

# Run test_triple_lib using full DB functionality.
sed -i 's/MySQL_insert_batch_size=100/MySQL_insert_batch_size=5000/' Data/StorageConfig-P*

EXTRA_FLAGS="-Dignore_triple_db_count=0 -Dreturn_triple_zero=0" $ROOT/compile.sh -O1 Programs/test_triple_lib || exit 1
./Scripts/run-online.sh Programs/test_triple_lib || exit 1

sed -i 's/MySQL_insert_batch_size=5000/MySQL_insert_batch_size=100/' Data/StorageConfig-P*


# Run test_dabit_lib using full DB functionality.
sed -i 's/MySQL_insert_batch_size=100/MySQL_insert_batch_size=1000/' Data/StorageConfig-P*

EXTRA_FLAGS="-Dignore_dabit_db_count=0 -Dreturn_dabit_zero=0" $ROOT/compile.sh -O1 Programs/test_dabit_lib || exit 1
./Scripts/run-online.sh Programs/test_dabit_lib || exit 1

sed -i 's/MySQL_insert_batch_size=1000/MySQL_insert_batch_size=100/' Data/StorageConfig-P*

make clean
make progs -j"$(nproc)"

printf "\n\n\n\n\n\n\n\n\n\n"
