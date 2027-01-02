/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef MATERIAL_STORE_H
#define MATERIAL_STORE_H

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <tuple>
#include <vector>
using namespace std;

/* Material made by an offline run (Player.x -mode offline) and used by an online run
 * (Player.x -mode online). It lives where Data/StorageConfig-P<i>.txt says: MySQL or files.
 *
 * Items are kept in blocks. A block is taken whole, and erased in the storage before its items
 * are returned: after a crash an item is lost, never used twice.
 *
 * Blocks are encrypted with AES-256-GCM, under a key that is never in the storage. The batch, the
 * player, the slot, the number of the block and the number of items are authenticated with it, so a
 * block that was changed or put in another place is refused.
 *
 * States of a batch: "new" while it is written, "ready", "in use" while an online run takes from
 * it. Only a run that ends with all its checks passed sets it back to "ready". Any other state is
 * refused, as a failed check can reveal the MAC key.
 */

// Above the numbers that LOADDABIT looks for in the same table
enum Material_Type {
  MATERIAL_TRIPLE= 101,
  MATERIAL_SQUARE= 102,
  MATERIAL_BIT= 103,
  MATERIAL_MASK= 104, // the part is the player that knows the clear value
  MATERIAL_MOD2= 105, // one item is 64 mod-2 triples, for sets without OT
  MATERIAL_DABIT= 106,
  // For sets with OT
  MATERIAL_ABIT= 107,
  MATERIAL_AAND= 108,
  MATERIAL_CIRCUIT= 109, // the part is the number of the circuit
  // Not in a batch: only counted (Material_Use). The part is the type of the triple
  MATERIAL_MATRIX= 110,
  // For two players (Offline/DPF.h)
  MATERIAL_DPF= 111, // the part is the number of bits
  MATERIAL_DPF_MASK= 112,
  MATERIAL_SHUFFLE= 113 // the part is the number of elements (Offline/Shuffles.h)
};

const char *material_name(unsigned int type);
// Says which one, for types that have parts
string material_part(unsigned int type, unsigned int part);

struct Material_Slot
{
  unsigned int type, part, thread;
  bool operator<(const Material_Slot &o) const
  {
    return tie(type, part, thread) < tie(o.type, o.part, o.thread);
  }
};

struct Material_Block
{
  unsigned int items;
  string data;
};

struct Material_Left
{
  unsigned long first; // number of the next block
  unsigned long items; // items left
};

class Material_Store
{
  mutex mtx; // one connection, used by every online thread
  map<Material_Slot, unsigned long> next;
  bool reading= false;
  string key; // of the blocks of this batch

  string place(const Material_Slot &slot, unsigned long number, unsigned int items) const;

protected:
  string batch;
  unsigned int player;

  // One process per player and batch
  virtual void lock(bool create)= 0;
  virtual void write_batch(const string &header, const string &tag, const string &state)= 0;
  virtual bool read_batch(string &header, string &tag, string &state)= 0;
  virtual void write_tag(const string &tag)= 0;
  virtual void write_state(const string &state)= 0;
  virtual void write_block(const Material_Slot &slot, unsigned long number, const Material_Block &block)= 0;
  // Called after every group of write_block: other users of the storage do not wait longer
  virtual void commit_blocks()
  {
  }
  // Called once after the last write_block: all blocks are on disk when it returns
  virtual void sync_blocks()= 0;
  // Reads a block and erases it, on disk too. False when there is no such block.
  virtual bool take_block(const Material_Slot &slot, unsigned long number, Material_Block &block)= 0;
  virtual map<Material_Slot, Material_Left> list_blocks()= 0;

public:
  Material_Store(unsigned int player) : player(player) {}
  Material_Store(const Material_Store &)= delete;
  Material_Store &operator=(const Material_Store &)= delete;
  virtual ~Material_Store()= default;

  static unique_ptr<Material_Store> create_from_config_file(unsigned int player);

  // Bytes that fit in one block
  virtual size_t max_block_size() const
  {
    return SIZE_MAX;
  }

  // 32 bytes, other ones for every batch. Needed before the first put or take
  void set_key(const string &block_key);

  // Offline run
  void begin_batch(const string &batch_id, const string &header, const string &tag);
  void set_tag(const string &tag); // replaces the one of begin_batch
  void put(const Material_Slot &slot, const Material_Block &block);
  void put_done();

  // Online run. Returns the header; tag and state are read with it
  string open_batch(const string &batch_id, string &tag);
  void begin_use();
  bool take(const Material_Slot &slot, Material_Block &block);

  // What is left, one line per slot. Equal on all players that can work together
  string positions();

  // The run ended and every check passed
  void end_clean();

  map<Material_Slot, Material_Left> left();
};

#endif
