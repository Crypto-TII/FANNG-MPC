#!/bin/bash

# Portably find the directory containing this script.
HERE=$(cd `dirname $0`; pwd)
# Assuming it lives in Scripts/, set ROOT to the root directory of the
# project.
ROOT=$HERE/../
. $HERE/gen-common.sh

OPTIONS="ONLY_ANDS ANDS_XORS";
echo "===== Welcome to the Circuit Generation for Offline GC =====";

ask_party

cd $ROOT
if [ $compile_flag = "y" ];
then
    # Selects the circuit
    echo "What Circuit are you interested on using?";
    echo "We support";
    echo "--> ONLY_ANDS";
    echo "--> ANDS_XORS";
    read -p "Enter the name [Default ONLY_ANDS]: " circuit_id;
    circuit_id=${circuit_id:-"ONLY_ANDS"};
    echo "The selected option is: $circuit_id";  

    # Selects How Many 
    read -p "How Many Circuits [Default 100]?: " total;
    total=${total:-100}
    echo "The number of circuits is: $total"; 
    
    # Edits the python file
    echo "Changing and Compiling the Files now!";  
    sed -i "s/circuit_id_ = .*/circuit_id_ = Circuit.$circuit_id/" Programs/gc_gen/gc_gen.mpc   
    sed -i "s/total_ = .*/total_ = $total/" Programs/gc_gen/gc_gen.mpc     
    ./compile.sh Programs/gc_gen;
fi;

run_parties gc_gen
