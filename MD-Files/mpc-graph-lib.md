# mpc_graph_theory_lib (an `SCALE-MAMBA` implementation for Basic Graph Theory)

[![forthebadge](https://forthebadge.com/images/badges/as-seen-on-tv.svg)](https://github.com/Crypto-TII/mpc_graph_theory_lib)\
This repository includes (currently we only recommend experimentation):

* `dijkstra_optimized`: `Dijkstra` with quadratic complexity from Aly and Cleemput.
* Will include complete test files.

## Pre-requisites
Nothing beyond FANNG-MPC. To test, run [`test_graph.mpc`](../Programs/test_graph/test_graph.mpc).

## Installation and Configuration
1. Download and configure `FANNG-MPC`.
   
2. **That's it** the Dijkstra algorithm over arithmetic circuits (without depending on ORAM) are included in the [`mpc_graph_lib.py`](../Compiler/mpc_graph_lib.py):
1. You can now run them and check all tests are in <span style='color:green'>green.</span> (NOT in <span style='color:red'>red.</span>)

## Roadmap
We understand several Items are missing from this library. We have plans to populate the following:
* Complete set of tests for `dijkstra_optimized` and sorting functionality on `test_graph.mpc`.
* Complete the permutation functionality missing in the library. 

## License
## Contact Information:
If you have questions please contact any of the authors. Current repo maintainer is: [Abdelrahaman ALY](mailto:abdelrahaman.aly@tii.ae). 
### Authors: 
Abdelrahaman ALY
