/*
Copyright (c) 2026, Technology Innovation Institute, Abu Dhabi.
All rights reserved.
*/

#ifndef KEY_BINDING_H
#define KEY_BINDING_H

#include "FHE/Ciphertext.h"
#include <condition_variable>
#include <mutex>
#include <string>
#include <vector>
using namespace std;

/* What must stay the same in all runs whose results are used together (MD-Files/keys-between-runs.md).
 *
 * Data/MacBinding-<i> holds the encrypted MAC keys of the players, as proven in the first run. Every later run
 * uses this copy. Encrypting the key files again would let a player change its share between two runs: shares
 * saved before have their MACs under the old key, new triples under the new one, and then a MAC check shows
 * the saved secret (ePrint 2026/2533).
 *
 * On sets with OT, Data/choicebits-P<i> holds the choice bits of the player and after them what the base OTs with the
 * other players gave in the first run. Doing these again would let a player change its key Delta: a bit saved before,
 * in a stored daBit or garbled circuit, has its MAC under the old Delta, a new bit under the new one, and when their
 * sum is opened, its MAC shows both shares. Each run makes its PRG seeds from these and a new nonce. The stored ones
 * never change, so an old copy of the file gives no PRG output a second time.
 *
 * A player uses only its own files, never the word of another player.
 */
class Key_Binding
{
  string name;  // of the file
  string start; // its first lines: what the ciphertexts belong to
  string file;  // all of it, empty before the first run has proven the keys. It ends with the hash of the rest
  bool fake= true;
  mutable mutex lock; // the first run saves the keys while programs already run
  mutable condition_variable saved;

  string ot_name, ot_id= "none", ot_seeds;
  void write_base_OTs();

public:
  // Reads the file, if there is one. fake: the run makes or uses fake material, and no binding
  void open(unsigned int player, bool fake_run, const string &fhe_key_hash);

  // The same on all players: the hash of the file, or "none", or "fake"
  string mac_id() const;
  // The same, but the first run waits until the keys are proven and saved
  string wait_for_mac_id() const;

  // False in the first run: then the keys have to be proven, and saved before anything is made with them
  bool load(vector<Ciphertext> &ctx_macs, const FHE_Params &params) const;
  void save(const vector<Ciphertext> &ctx_macs);

  // False when the file has no choice bits, or those of a version that did the base OTs in every run
  bool open_base_OTs(unsigned int player);
  // Ends a file that holds new choice bits
  void no_base_OTs_yet(unsigned int player);
  void save_base_OTs(const string &id, const string &seeds);
  // The same on all players, or "none"
  const string &base_OT_id() const
  {
    return ot_id;
  }
  const string &base_OT_seeds() const
  {
    return ot_seeds;
  }
};

string hex(const string &bytes);
string read_all(const string &name);

// These return when the text is on the disk. replace_synced never leaves a half-written file. rename_synced is its
// second half, for a text that was already written to <name>.new
void write_synced(const string &name, const string &text, int flags);
void replace_synced(const string &name, const string &text);
void rename_synced(const string &name);
void sync_data_folder();

#endif
