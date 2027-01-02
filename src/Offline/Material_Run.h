/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef MATERIAL_RUN_H
#define MATERIAL_RUN_H

#include "Key_Binding.h"
#include "LSSS/Share.h"
#include "LSSS/Share2.h"
#include "Material_Store.h"
#include "OT/LaAND.h"
#include "System/Player.h"
#include <list>
#include <map>

/* The three ways to run Player.x:
 *   all      make material and use it at the same time
 *   offline  only make material and store it as one batch
 *   online   only use a stored batch; no thread that makes material is started
 */
enum class Run_Mode { all,
                      offline,
                      online };

// Erasing a block takes a wait for the disk, so a block holds more than one garbled circuit, up to this size
const size_t circuits_block_size= 4 << 20;

class Material_Run
{
  unique_ptr<Material_Store> store;
  unsigned int me= 0;

  void prepare(const SystemData &SD, const vector<gfp> &MacK, unsigned int threads, const string &program, string &settings);
  Material_Block next_block(unsigned int type, unsigned int part, unsigned int thread, size_t item_size);
  string make_header(const string &batch_id, unsigned int players, unsigned int threads, bool is_mock) const;
  string choicebits; // of this player, on sets with OT
  string batch_tag;  // offline: completed when the encrypted MAC keys exist

  void prepare_choicebits();
  string key_tags(const vector<gfp> &MacK, bool new_secret) const;
  void mark_key(const vector<gfp> &MacK) const;
  void check_key(const vector<gfp> &MacK) const;
  bool had_binding(const vector<gfp> &MacK) const;
  string secret(bool create) const;
  string block_key() const;
  string make_tag(const string &header, const vector<gfp> &MacK, const string &choicebits, bool new_secret) const;
  string add_binding(const string &tag) const;
  // One item of this size, for types where a block holds more than one
  string take_item(unsigned int type, unsigned int part, unsigned int thread, size_t size);
  template<class SBit>
  void put_pairs(unsigned int thread, const vector<Share> &bp, const vector<SBit> &b2, size_t size2);
  template<class SBit>
  void take_pairs(unsigned int thread, vector<Share> &bp, vector<SBit> &b2, size_t size2, const SBit &one);
  void put(unsigned int type, unsigned int part, unsigned int thread, vector<list<Share> *> lists, list<gfp> *clear);
  void take(unsigned int type, unsigned int part, unsigned int thread, vector<list<Share> *> lists, list<gfp> *clear);

public:
  Run_Mode mode= Run_Mode::all;
  string batch;            // the batch to use, for online
  bool mock= false;        // -mock-material given
  string memory;           // old or empty: where the memory comes from
  string memory_keys;      // old memory: the keys it was made under, as Key_Binding::mac_id
  // per thread, for offline: triples, squares, bits, input masks per player, words of mod-2 triples, daBits,
  // shared random bits (OT), AND triples (OT)
  unsigned int amounts[8]= {0, 0, 0, 0, 0, 0, 0, 0};
  map<unsigned int, unsigned int> circuits; // number of a circuit -> how many garbled ones per thread, for offline
  map<unsigned int, unsigned int> dpfs;     // bits -> how many DPF items per thread, for offline
  unsigned int dpf_masks= 0;
  map<unsigned int, unsigned int> shuffles; // elements -> how many shuffles per thread, for offline
  unsigned int fhe_factories= 0;
  string fhe_key_hash; // of the public key, on full threshold sets
  Key_Binding keys;

  // Offline run that makes daBits, or the material of the OT based sharing mod 2
  bool wants_bits() const
  {
    return amounts[5] + amounts[6] + amounts[7] > 0 || !circuits.empty();
  }
  bool wants_dpfs() const
  {
    return !dpfs.empty() || dpf_masks > 0;
  }
  // Offline run that needs a thread for what is made out of triples, bits and input masks
  bool wants_online_thread() const
  {
    return wants_bits() || wants_dpfs() || !shuffles.empty();
  }

  // First run: keeps the encrypted MAC keys, and remembers that the key share in Data/ has them now
  void keep_mac_keys(const vector<Ciphertext> &ctx_macs, const vector<gfp> &MacK);
  // What a file with shares has to name (output_shares): the encrypted MAC keys they were made under
  string share_keys() const;

  // A run that does not end cleanly ends the keys in Data/
  bool guards_keys() const;

  // Does nothing in mode all on sets without MACs and OT. Compares the settings of all players over a connection of its own.
  // program: what must be equal on all players in a run that uses material. In the other modes a time limit runs until connected()
  void start(unsigned int my_number, const SystemData &SD, SSL_CTX *ctx, const vector<unsigned int> &portnum,
             const vector<gfp> &MacK, unsigned int threads, const string &program);
  // For Test/Mock-Material: opens a batch of mock material for one player, without a network. finish() ends it
  void start_mock(unsigned int player, const SystemData &SD, const vector<gfp> &MacK, unsigned int threads, const string &batch_id);
  // All players are connected, nothing has been made or taken yet: from here on the keys and the batch are in use
  void connected(const vector<gfp> &MacK);

  // Offline: store new items. The lists are emptied. An input mask also has the clear value, on its owner only
  void put_triples(unsigned int thread, list<Share> &a, list<Share> &b, list<Share> &c);
  void put_squares(unsigned int thread, list<Share> &a, list<Share> &b);
  void put_bits(unsigned int thread, list<Share> &b);
  void put_masks(unsigned int thread, unsigned int owner, list<Share> &a, list<gfp> &clear);
  void put_mod2(unsigned int thread, list<vector<Share2>> &t);
  void put_daBits(unsigned int thread, const vector<Share> &bp, const vector<Share2> &b2);
  void put_daBits(unsigned int thread, const vector<Share> &bp, const vector<aBit> &b2);
  void put_aBits(unsigned int thread, list<aBit> &b);
  void put_aANDs(unsigned int thread, list<aTriple> &t);
  void put_circuits(unsigned int thread, unsigned int number, const Material_Block &garbled);
  // MATERIAL_DPF of n bits or MATERIAL_DPF_MASK: items in their stored form, all of the same length
  void put_dpfs(unsigned int type, unsigned int n, unsigned int thread, const vector<string> &items);
  void put_shuffles(unsigned int thread, unsigned int n, const Material_Block &block);

  // Online: take one block and add it to the lists. Throws when there is nothing left
  void take_triples(unsigned int thread, list<Share> &a, list<Share> &b, list<Share> &c);
  void take_squares(unsigned int thread, list<Share> &a, list<Share> &b);
  void take_bits(unsigned int thread, list<Share> &b);
  void take_masks(unsigned int thread, unsigned int owner, list<Share> &a, list<gfp> &clear);
  void take_mod2(unsigned int thread, list<vector<Share2>> &t);
  void take_daBits(unsigned int thread, vector<Share> &bp, vector<Share2> &b2);
  void take_daBits(unsigned int thread, vector<Share> &bp, vector<aBit> &b2);
  void take_aBits(unsigned int thread, list<aBit> &b);
  void take_aANDs(unsigned int thread, list<aTriple> &t);
  string take_circuit(unsigned int thread, unsigned int number, size_t size);
  string take_dpfs(unsigned int type, unsigned int n, unsigned int thread);
  string take_shuffle(unsigned int thread, unsigned int n, size_t size);

  // Online: stops an instruction that makes material or loads it from outside the batch
  void refuse_online(const char *instruction) const;

  // The run ended and every check passed
  void finish();
};

extern Material_Run material_run;

#endif
