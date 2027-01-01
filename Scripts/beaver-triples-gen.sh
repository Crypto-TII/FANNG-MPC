#!/bin/bash

# Portably find the directory containing this script.
HERE=$(cd `dirname $0`; pwd)
# Assuming it lives in Scripts/, set ROOT to the root directory of the
# project.
ROOT=$HERE/../
. $HERE/gen-common.sh

echo "===== Welcome to the Beaver Triples Generation program =====";
echo "";
echo "This program does a cool thing!"; 
echo "It helps you generate secret shares of random Beaver Triples.";
echo "You get to choose how many triples you want to generate.";
echo "These secret shares are super secure and get stored in each party's private database.";
echo "Neat, right? Let's get started ...";
echo "";

ask_party

cd $ROOT
if [ $compile_flag = "y" ];
then
    echo "How many random Beaver triples you wanna generate?";
    echo "Each triple is of the form (a,b,c) with c = a * b.";
    echo "The most common choices is 100.";
    echo "";

    while true; do
        # Selects How Many 
        read -p "How many random Beaver triples needs to be generated [Default 100]?: " total;
        total=${total:-100};
        echo "The number of random Beaver triples generated will be: $total"; 
        echo "";
        
        # Client confirmation 
        echo "So, you want to generate $total random Beaver triples"; 
        read -p "Is this correct? (y/n): " confirm_msg;
        echo "";
        if [[ "$confirm_msg" == "y" || "$confirm_msg" == "Y" ]]; then
            break;
        else
            echo "No problem. Please enter the values once again.";
            echo "";
        fi
    done
    
    # Edits the python file
    echo "Changing and Compiling the Files now!";    
    sed -i "s/total_ = .*/total_ = $total/" Programs/beaver_triples_gen/beaver_triples_gen.mpc     
    ./compile.sh Programs/beaver_triples_gen;
fi;

run_parties beaver_triples_gen
