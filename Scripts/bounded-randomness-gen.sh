#!/bin/bash

# Portably find the directory containing this script.
HERE=$(cd `dirname $0`; pwd)
# Assuming it lives in Scripts/, set ROOT to the root directory of the
# project.
ROOT=$HERE/../
. $HERE/gen-common.sh

echo "===== Welcome to the Bounded Randomness Generation program =====";
echo "";
echo "This program does a cool thing!"; 
echo "It helps you generate secret shares of random values.";
echo "You get to choose how many values you want and set a limit for them.";
echo "These secret shares are super secure and get stored in each party's private database.";
echo "Neat, right? Let's get started ...";
echo "";

ask_party

cd $ROOT
if [ $compile_flag = "y" ];
then
    echo "What's the bound for the random value you wanna generate?";
    echo "The value generated will be smaller than 2 to the power of the bound.";
    echo "The most common choices is 40.";
    echo "";

    while true; do
        # Selects the bound
        read -p "Enter the bound [Default 40]: " bound;
        bound=${bound:-40};
        echo "The selected bound is: $bound";  
        echo "";

        # Selects How Many 
        read -p "How many random values needs to be generated [Default 100]?: " total;
        total=${total:-100};
        echo "The number of random values generated will be: $total"; 
        echo "";
        
        # Client confirmation 
        echo "So, you want to generate $total random values with the bound $bound"; 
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
    sed -i "s/bound_ = .*/bound_ = $bound/" Programs/bounded_randomness_gen/bounded_randomness_gen.mpc   
    sed -i "s/total_ = .*/total_ = $total/" Programs/bounded_randomness_gen/bounded_randomness_gen.mpc     
    ./compile.sh Programs/bounded_randomness_gen;
fi;

run_parties bounded_randomness_gen
