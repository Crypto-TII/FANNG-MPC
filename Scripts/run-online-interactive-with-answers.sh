#!/bin/bash

# Usage: run-online-interactive-with-answers.sh "<answers>" <program>
# As run-online.sh, but every player reads the answers; P<player>- goes in front of the .txt file names.
PLAYER_ANSWERS=$1 exec $(cd `dirname $0`; pwd)/run-online.sh $2
