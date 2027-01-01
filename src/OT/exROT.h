/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#ifndef exROT_H
#define exROT_H

#include "COT.h"
#include "LSSS/PRSS.h"
#include "Math/gf2n.h"
#include "Math/gfp.h"
#include "System/Player.h"
#include "Tools/MMO.h"
#include "cryptopp/randpool.h"
// ePrint 2015/472 Fig.15

/*

Now to get your ext_ROT (extended ROT) what you
should do is produce the COTs for the receivers
input bits. Then you get a bunch of
    M_0^i, M_1^i=M_0^i+Delta,   M_b^i
values. Each of which is a gf2n element. Then you
can convert these into ext_ROTs (defined over gf2n)
by simply hashing each value by applying the MMO
function (use the amortization of 128 bits is probably
good).

This gives you OTs of
    R_0^i,   R_1^i,   R_b^i
which are gf2n elements. Suggest defining a class in
the OT directory to do this. Probably needs to have
the COT class as member values

Then what you need, for your application, to do is convert
this output into gfp elements. Let log_2 p = ell. And set
k = ceil((ell+128)/128).

Now take k outputs from the above ext_ROT so we have
     R_b^1,...,R_b^k
Using the gf2n function store_into_buffer stick these into
a uint8_t buffer of size k*16.

*/

/* The outputs are checked with the KOS check (next_checked_iteration in COT.h),
 * so a receiver that uses different choice bits in different rows is caught
 * except with probability 2^-c, where c is the number of bits of Delta it then
 * learns.
 *
 * The check shows the sender xc = sum chi_i x_i, a random GF(2^128) combination
 * of the receiver's choice bits x_i. So the receiver adds exROT_extra OTs with
 * random choice bits and both sides drop them after the check. Their part of
 * xc is a uniform element of GF(2^128), so xc says nothing about the real
 * choice bits, unless their 256 random chi_i do not span GF(2^128) over GF(2):
 * probability at most 2^128 * 2^-256 = 2^-128.
 */
#define exROT_extra (2 * OT_comp_sec)

class exROT_Sender
{
  unsigned int nb_rcver;
  Receiver_COT COTR;
  gf2n Delta;

  //MMO related stuff
  MMO mmo;
  uint8_t base_key[AES_BLK_SIZE];
  unsigned int counter;

public:
  //ROT with player i, P is receiver
  void init(Player &P, int i, CryptoPP::RandomPool &RNG, vector<int> &choicebits, unsigned int connectionNb= 2);

  //Gets size gfp elements out of the OT (times 2 for Sender)
  void next_iteration(Player &P, unsigned int size, vector<vector<gf2n>> &out_vec);
};

class exROT_Receiver
{
  unsigned int nb_sender;
  Sender_COT COTS;
  PRNG G; // choice bits of the extra OTs

  //MMO related stuff
  MMO mmo;
  uint8_t base_key[AES_BLK_SIZE];
  unsigned int counter;

public:
  //ROT with player i, P is receiver
  void init(Player &P, int i, CryptoPP::RandomPool &RNG, unsigned int connectionNb= 2);

  //Gets size gfp elements out of the OT, choosing via choice_vec
  void next_iteration(Player &P, unsigned int size, BitVector &choice_vec, vector<gf2n> &out_vec);
};

#endif
