/*
Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef SHUFFLES_H
#define SHUFFLES_H

#include "LSSS/Share.h"
#include "System/Player.h"
#include "offline_data.h"

/* Secret orders that an offline run makes and an online run uses (MD-Files/permutation-lib.md).
 *
 * An item is for n elements. Each of some players, one of them honest, has drawn a uniform permutation, and the item
 * has shares of the control bits of their Waksman networks, one network after the other. All of them were checked to
 * be 0 or 1.
 */

// The first of the smallest sets of players that can reconstruct: the same as _enough_players of Compiler/permutation_lib.py
vector<unsigned int> enough_players();

// Shares in one item
size_t shuffle_size(unsigned int n);

// For -mode offline: material_run.shuffles for one thread
void make_and_store_shuffles(int thread, Player &P, offline_control_data &OCD);

// For -mode online: an item that no run has used, and no run will
void take_shuffle(vector<Share> &bits, unsigned int n, int thread, unsigned int me);

#endif
