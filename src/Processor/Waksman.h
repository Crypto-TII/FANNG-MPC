/*
Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef _Waksman
#define _Waksman

/* Waksman's permutation network (Journal of the ACM 15(1), 1968), for any number of elements as in Beauquier and
 * Darrot, "On arbitrary size Waksman networks and their vulnerability" (2002). The switches are numbered as in
 * _waksman_network of Compiler/permutation_lib.py.
 */

#include "Tools/random.h"

#include <cstdint>
#include <vector>
using namespace std;

// Number of switches for n elements
unsigned int waksman_size(unsigned int n);

// The control bits that bring element i to place permutation[i]
vector<uint8_t> waksman_bits(vector<unsigned int> permutation);

// A uniform permutation of 0..n-1
vector<unsigned int> uniform_permutation(unsigned int n, PRNG &G);

#endif
