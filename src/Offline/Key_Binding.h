/*
Copyright (c) 2026, Technology Innovation Institute, Abu Dhabi.
All rights reserved.
*/

#ifndef KEY_BINDING_H
#define KEY_BINDING_H

#include "FHE/Ciphertext.h"
#include <string>
#include <vector>
using namespace std;

/* What must stay the same in all runs whose results are used together (MD-Files/keys-between-runs.md).
 *
 * Data/MacBinding-<i> holds the encrypted MAC keys of the players, as proven in the first run. Every later run
 * uses this copy. Encrypting the key files again would let a player change its share between two runs: shares
 * saved before have their MACs under the old key, new triples under the new one, and then a MAC check shows
 * the saved secret (ePrint 2026/2533).
 * A player uses only its own file, never the word of another player.
 */
class Key_Binding
{
  string name;  // of the file
  string start; // its first lines: what the ciphertexts belong to
  string file;  // all of it, empty before the first run has proven the keys. It ends with the hash of the rest
  bool fake= true;

public:
  // Reads the file, if there is one. fake: the run makes or uses fake material, and no binding
  void open(unsigned int player, bool fake_run, const string &fhe_key_hash);

  // The same on all players: the hash of the file, or "none", or "fake"
  string mac_id() const;

  // False in the first run: then the keys have to be proven, and saved before anything is made with them
  bool load(vector<Ciphertext> &ctx_macs, const FHE_Params &params) const;
  void save(const vector<Ciphertext> &ctx_macs);
};

string hex(const string &bytes);
string read_all(const string &name);

// These return when the text is on the disk. replace_synced never leaves a half-written file
void write_synced(const string &name, const string &text, int flags);
void replace_synced(const string &name, const string &text);
void sync_data_folder();

#endif
