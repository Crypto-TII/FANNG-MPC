/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef DPF_H
#define DPF_H

#include "LSSS/Share.h"
#include "System/Player.h"
#include <cstdint>
#include <deque>
#include <map>
#include <memory>

class offline_control_data;

// For an offline run: z[i]= x[i] * y[i] with triples. Opens on connection 0; the caller runs the MAC check
vector<Share> multiply(const vector<Share> &x, const vector<Share> &y, int thread, Player &P, offline_control_data &OCD);

/* Distributed point functions with MACs, for two players with full threshold (MD-Files/dpf.md).
 *
 * An item hides a random r in [0, 2^n). For a public v each player computes from its item alone its
 * share, with MACs, of f(v): 1 if v == r, else 0.
 *   Key form, from a dealer: the tree of Boyle, Gilboa and Ishai (CCS 2016), a seed per player and
 *   correction words that both players hold.
 *   Table form, made by the players: the shares of all 2^n values.
 *
 * No address in memory depends on a seed, a control bit or a share, and neither does a branch of the tree. The
 * arithmetic modulo p has branches.
 */
class DPF_Item
{
public:
  static const unsigned int max_n= 20, max_table_n= 10;

  unsigned int n;
  Share r;
  string common; // what both players hold: the correction words, or a random number for a table
  uint8_t seed[16];
  vector<gfp> table; // empty in key form. For each v the value, then its MACs

  // Field elements per v
  static unsigned int width()
  {
    return 1 + Share::SD.nmacs;
  }

  // Shares of f(v) for v= first, ..., first + count - 1, below 2^n
  void evaluate(gfp *out, unsigned int first, unsigned int count) const;

  // The keys of the two players for a place r and the values 1 (or 0), MAC key, ... there. For a dealer
  static void make_keys(DPF_Item (&items)[2], unsigned int r, const vector<gfp> &values, const uint8_t (&seeds)[2][16]);

  // Stored form
  void output(string &s) const;
  void input(const string &s, size_t &at, unsigned int player, unsigned int size);
};

// The rest of the mask of one value: a random bit and a random number of 40 bits
struct DPF_Mask
{
  static const unsigned int bits= 40;

  Share t, s;
  string common;

  void output(string &o) const;
  void input(const string &o, size_t &at, unsigned int player);
};

// What one online thread needs for MASKDPF and EVALDPF
class DPF_Handles
{
  struct Digit
  {
    shared_ptr<const DPF_Item> item;
    long place; // -1 until the first evaluation
    vector<gfp> all;
  };
  struct Handle
  {
    long number;
    vector<Digit> digits;
  };
  map<int, Handle> handles; // by register: a new handle in it ends the old one
  map<unsigned int, deque<shared_ptr<const DPF_Item>>> items; // by n
  deque<DPF_Mask> masks;

  void load(unsigned int type, unsigned int n, int thread, Player &P);

public:
  /* A new handle for d items of n bits. R= t 2^K + s 2^(K+1) + sum of r_b 2^(n b), with K= n d:
   * the caller adds it to a value and shows it to nobody
   */
  long mask(Share &R, Share &t, int reg, unsigned int n, unsigned int d, int thread, Player &P);

  // Shares of f((place - start - j) mod 2^n), for j < count, of one digit of a handle
  void evaluate(vector<gfp> &out, long handle, unsigned int digit, long place, long start, unsigned int count, const Player &P);
};

// Offline run: makes the DPF items, in table form, and the masks that material_run asks for
void make_and_store_dpfs(int thread, Player &P, offline_control_data &OCD);

#endif
