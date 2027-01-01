# Shared by the *-gen.sh scripts: which party to run, whether to compile, and the run itself.
# The caller sets ROOT and the program name.

# Sets party_flag, party_number and compile_flag
ask_party() {
    #Decides to compile or not
    echo "What would you like to do?";
    echo "--> 1. Instantiate 1 Party";
    echo "--> 2. Run all Parties";
    read -p "Please Choose [Default 2]?: " party_flag;
    party_flag=${party_flag:-2};
    echo "The selected option is: $party_flag";
    echo "";

    compile_flag="y";
    if [ $party_flag -eq 1 ];
    then
        read -p "What party are you? [Default 0]: " party_number;
        party_number=${party_number:-0};
        echo "The selected party is: $party_number";
        echo "";

        if [ $party_number -ne 0 ];
        then
            read -p "Would you like to compile (y/n)? [Default n]: " compile_flag;
            compile_flag=${compile_flag:-"n"};
            echo "The selected option is: $compile_flag";
            echo "";
        fi;
    fi;
}

# run_parties <program>
run_parties() {
    if [ $party_flag -eq 2 ];
    then
       echo "Executing in a Single Machine:";
       ./Scripts/run-online.sh Programs/$1;
    else
       echo "Executing Party $party_number:";
       ./Player.x $party_number Programs/$1;
    fi;

    echo "";
    echo "Thanks and Have a Nice Day!";
}
