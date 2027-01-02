/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#ifndef _Processor_IO
#define _Processor_IO

/* Class for handling private input and output from parties */
#include "Offline/offline_data.h"
#include "System/Player.h"

template<class SRegint, class SBit>
class Processor;
template<class SRegint, class SBit>
class Machine;

#include <deque>
using namespace std;

template<class SRegint, class SBit>
class Processor_IO
{
  vector<Share> rshares;
  vector<gfp> epsilon;
  string pair_keys[3]; // reshare_permutation: entry i is the key of the two players other than i

  void Common_Subroutine_I(unsigned int player, unsigned int channel,
                           unsigned int number,
                           Processor<SRegint, SBit> &Proc, Player &P,
                           Machine<SRegint, SBit> &machine,
                           offline_control_data &OCD,
                           const vector<gfp> *values= nullptr);

  void Common_Subroutine_O(unsigned int player, unsigned int number,
                           Processor<SRegint, SBit> &Proc, Player &P,
                           offline_control_data &OCD);

public:
  Processor_IO(unsigned int nplayers)
      : rshares(nplayers)
  {
    ;
  }

  // Get a private input values from a player on a given channel. That player
  // takes them from values, if given, and not from the channel
  void private_input(unsigned int player, int target, unsigned int channel,
                     Processor<SRegint, SBit> &Proc, Player &P,
                     Machine<SRegint, SBit> &machine, offline_control_data &OCD,
                     unsigned int vectorize= 1,
                     const vector<gfp> *values= nullptr);

  // The player draws a uniform permutation of n elements and inputs the
  // number control bits of its Waksman network, or for number= n * n the
  // matrix M of the permutation, row by row: M * x is x in the new order.
  // Bit i of players says if
  // player i gives a permutation, too: they must be a qualified set, so that
  // one of them is honest. Without players, the target gets the bits of all
  // networks of a stored shuffle (Offline/Shuffles.h)
  void private_permutation(unsigned int player, int target, unsigned int n, unsigned int players,
                           Processor<SRegint, SBit> &Proc, Player &P,
                           Machine<SRegint, SBit> &machine, offline_control_data &OCD,
                           unsigned int number);

  // Three players with Shamir sharing and threshold one: the two players other
  // than left_out move the n rows of the source in an order that only they
  // know, and share the result again. The order follows from their common key
  // and the public number. Each of them can add any value to the result: the
  // program checks it (Compiler/permutation_lib.py)
  void reshare_permutation(unsigned int left_out, int target, int source, const gfp &number,
                           unsigned int n, bool inverse,
                           Processor<SRegint, SBit> &Proc, Player &P,
                           unsigned int size);

  // Output a private value to a player on a channel
  void private_output(unsigned int player, int source, unsigned int channel,
                      Processor<SRegint, SBit> &Proc, Player &P,
                      Machine<SRegint, SBit> &machine,
                      offline_control_data &OCD,
                      unsigned int vectorize= 1);

  // Get n private input values from a player on a given channel and
  // assign them to memory location given by register in target
  void mprivate_input(unsigned int player, int target, unsigned int channel,
                      unsigned int n,
                      Processor<SRegint, SBit> &Proc, Player &P,
                      Machine<SRegint, SBit> &machine, offline_control_data &OCD,
                      unsigned int vectorize= 1);

  // Output n private value to a player on a channel where values
  // come from memory location given by register in source
  void mprivate_output(unsigned int player, int source, unsigned int channel,
                       unsigned int n,
                       Processor<SRegint, SBit> &Proc, Player &P,
                       Machine<SRegint, SBit> &machine,
                       offline_control_data &OCD,
                       unsigned int vectorize= 1);
};

#endif
