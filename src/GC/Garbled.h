/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/
#ifndef _Garbled
#define _Garbled

/* This defines a GC using the method of 2017/214,
 * we use this rather than 2017/189 as we want active
 * functionality. And the protocol of 2017/214 is easier
 * to adapt to this case.
 *
 * As the circular 2-correlation robust PRF F_K(m) for 
 * K=(k1,k2) we use the * following function, MMO based function.
 * The tweak with the keys is to enable free-XOR to be
 * secure, with "*x" meaning multiplying by x in GF(2^128)
 *
 *   M = m xor (k1*x) xor (k2*x^2)
 *   c = AES_k(sigma(M)) xor sigma(M)
 *
 * where sigma(s) = (_mm_shuffle_epi32 ( a , 78)) xor (_mm_and_si128 ( a , mask))
 * with mask = 1^64 || 0^64.
 *
 * For the MMO key we use a per circuit agreed random key
 *   - This is secure only because we garble SMALL circuits in
 *     SCALE, and build bigger circuits out of sequential
 *     execution of small circuits.
 */

#include "Circuit.h"
#include "OT/aAND_Thread.h"
#include "Tools/MMO.h"

/* The Base_Garbled_Circuit operates on inputs which are secret
 * shared. The derived class operates on inputs which are given
 * by each player
 */

class Base_Garbled_Circuit
{

  MMO mmo;

protected:
  void apply_PRF(vector<gf2n> &ans,
                 const gf2n &k1, const gf2n &k2, unsigned int g);

  // Shared signal bits
  vector<aBit> lambda;

  // Wire labels
  vector<vector<gf2n>> k;

  // Shares of garbled AND gates
  // When opened these become the sums across all players
  vector<vector<vector<vector<gf2n>>>> gab;

  // The wire labels for the "one" wire
  //   - An invert is (a XOR 1) so we use a fixed
  //     wire label for the one wire
  // One label per party. When opened we add in Delta here
  vector<gf2n> one_label;

  void Open_Garbling(Player &P);

public:

  bool operator==(const Base_Garbled_Circuit &other) const
  {
    return lambda == other.lambda && k == other.k && gab == other.gab && one_label == other.one_label;
  }

  void Garble(const Circuit &C,
              Player &P,
              unsigned int online_thread_no);

  // This is the core-evaluate routine
  //   Gamma holds the external values for all wires
  // On entry these are defined for all input values of the circuit
  // On exit these are defined for all wires in the circuit
  //    - And thus the external values of the output wires
  void Evaluate_Core(vector<int> &Gamma,
                     const Circuit &C, Player &P);

  // This gives the reactive GC functionality
  // The inputs are vectors of shared bits, the outputs are
  // also vectors of shared bits
  void Evaluate(vector<vector<aBit>> &output,
                const vector<vector<aBit>> &input,
                const Circuit &C, Player &P);

  // The circuit C as bytes, for storage: every wire label, share and table of this player
  static size_t size(const Circuit &C, unsigned int players);
  string output() const;
  void input(const string &s, const Circuit &C, unsigned int players);

  // Online run: takes a stored circuit. Otherwise garbles one
  void Garble_Or_Take(unsigned int circuit_number, Player &P, unsigned int online_thread_no);

  MMO get_mmo() const;

  vector<aBit> get_lambda() const;

  vector<vector<gf2n>> get_k() const;

  vector<vector<vector<vector<gf2n>>>> get_gab() const;

  vector<gf2n> get_one_label() const;

  void set_mmo(const MMO &mmo);

  void set_lambda(const vector<aBit> &lambda);

  void set_k(const vector<vector<gf2n>> &k);

  void set_gab(vector<vector<vector<vector<gf2n>>>> gab);

  void set_one_label(vector<gf2n> one_label);
};

#endif
