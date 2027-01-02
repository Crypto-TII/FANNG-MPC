/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Material_Run.h"
#include "DPF.h"
#include "Shuffles.h"
#include "Material_Use.h"
#include "GC/Base_Circuits.h"
#include "GC/Garbled.h"
#include "OT/COT.h"
#include "OT/Choicebits.h"
#include "System/Networking.h"
#include "Tools/Crypto.h"
#include "config.h"
#include <csignal>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <openssl/crypto.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <sstream>
#include <sys/file.h>
#include <unistd.h>

Material_Run material_run;

extern Base_Circuits Global_Circuit_Store;

namespace
{
const unsigned int items_per_block= 1024;
const unsigned int connect_limit= 300; // seconds

void too_late(int)
{
  const char text[]= "The players did not connect in time: do all of them run with the same -mode?\n";
  if (write(STDERR_FILENO, text, sizeof(text) - 1) < 0)
    {
      _exit(2);
    }
  _exit(1);
}

size_t share2_size(unsigned int player)
{
  return 1 + Share2::SD.M.shares_per_player(player) * sizeof(word);
}

string hmac(const string &secret, const string &text)
{
  unsigned char tag[EVP_MAX_MD_SIZE];
  unsigned int length= 0;
  if (HMAC(EVP_sha256(), secret.data(), secret.size(), (const unsigned char *) text.data(), text.size(), tag, &length) == NULL)
    {
      throw runtime_error("could not compute an HMAC");
    }
  return string((char *) tag, length);
}

string key_mark(unsigned int player)
{
  return "Data/MaterialKey-" + to_string(player) + ".in-use";
}

// The keys of all runs that did not end cleanly, for ever
string burned_keys(unsigned int player)
{
  return "Data/MaterialKey-" + to_string(player) + ".burned";
}

// The MAC key shares that had a Data/MacBinding-<i>, for ever
string bound_keys(unsigned int player)
{
  return "Data/MaterialKey-" + to_string(player) + ".bound";
}

// The number in the header line "<name> <number>"
unsigned int header_number(const string &header, const string &name)
{
  istringstream lines(header);
  string word;
  unsigned int number;
  for (string line; getline(lines, line);)
    {
      istringstream l(line);
      if (l >> word >> number && word == name)
        {
          return number;
        }
    }
  throw runtime_error("the header of the batch has no '" + name + "'");
}

// Sends mine to all and returns what each player sent. All players see the same or this throws
vector<string> send_and_collect(Player &P, const string &mine)
{
  vector<string> o(P.nplayers());
  o[P.whoami()]= mine;
  P.Broadcast_Receive(o, true, 0);
  P.Check_Broadcast(0);
  return o;
}
} // namespace

string Material_Run::make_header(const string &batch_id, unsigned int players, unsigned int threads, bool is_mock) const
{
  ostringstream h;
  h << "version 2\nbatch " << batch_id << "\nplayers " << players << "\nthreads " << threads << "\nmock " << is_mock
    << "\nsharing " << hex(Hash(read_all("Data/SharingData.txt"))) << "\n";
  return h.str();
}

// The secret of this player that never leaves Data/
string Material_Run::secret(bool create) const
{
  const string name= "Data/MaterialKey-" + to_string(me) + ".key";
  if (create && access(name.c_str(), F_OK) != 0)
    {
      unsigned char random[32];
      if (RAND_bytes(random, sizeof(random)) != 1)
        {
          throw runtime_error("no random bytes for " + name);
        }
      replace_synced(name, hex(string((char *) random, sizeof(random))));
    }
  string s= read_all(name);
  if (s.size() != 64)
    {
      throw file_error(name + " must hold 64 characters");
    }
  return s;
}

// Encrypts the blocks of this batch. The text is never the start of one that make_tag uses
string Material_Run::block_key() const
{
  return hmac(secret(false), "key of the blocks\nbatch " + batch + "\nplayer " + to_string(me) + "\n");
}

/* Shows that a batch was made by this player under the MAC keys it has now, without telling
 * a reader of the storage anything about the keys: the secret never leaves Data/.
 */
string Material_Run::make_tag(const string &header, const vector<gfp> &MacK, const string &choicebits, bool new_secret) const
{
  ostringstream data;
  data << header << "player " << me << "\n";
  for (const gfp &k : MacK)
    {
      data << k << "\n";
    }
  data << choicebits;
  return hex(hmac(secret(new_secret), data.str()));
}

// The tag of a batch also covers the encrypted MAC keys. The first offline run makes them after the batch is opened
string Material_Run::add_binding(const string &tag) const
{
  return make_tag(tag + "\nencrypted MAC keys " + keys.mac_id() + "\n", {}, "", false);
}

bool Material_Run::guards_keys() const
{
  return Share::SD.nmacs > 0 || Share::SD.Etype == HSS;
}

/* A failed MAC check shows a cheater the MAC key, and a dropped connection can hide it as a crash.
 * Each run that fails can also tell a cheater something about the choice bits, the key of the OT
 * based sharing. So a file in Data/ says that a run uses the keys; only a clean end removes it.
 * While it is there, no run starts with either of them. It holds one tag per key.
 * When a run with new keys replaces it, the old tags move to a list that is never emptied: a key that
 * may be known stays refused when it is put back later.
 */
string Material_Run::key_tags(const vector<gfp> &MacK, bool new_secret) const
{
  string tags;
  if (Share::SD.nmacs > 0)
    {
      tags+= make_tag("key in use\n", MacK, "", new_secret) + "\n";
    }
  if (Share::SD.Etype == HSS)
    {
      tags+= make_tag("choice bits in use\n", {}, choicebits, new_secret) + "\n";
    }
  return tags;
}

/* When Data/MacBinding-<i> is lost, a new one must not be made for the same key share: another player could take a
 * new share for it, and what was saved before has its MACs under the old sum.
 */
bool Material_Run::had_binding(const vector<gfp> &MacK) const
{
  return access(bound_keys(me).c_str(), F_OK) == 0 &&
         ("\n" + read_all(bound_keys(me)) + "\n").find("\n" + make_tag("key with a binding\n", MacK, "", false) + "\n") != string::npos;
}

void Material_Run::keep_mac_keys(const vector<Ciphertext> &ctx_macs, const vector<gfp> &MacK)
{
  if (keys.mac_id() != "fake")
    {
      // First, so that no stop leaves a binding that nothing remembers
      write_synced(bound_keys(me), "\n" + make_tag("key with a binding\n", MacK, "", true) + "\n", O_APPEND);
      sync_data_folder();
    }
  keys.save(ctx_macs);
}

string Material_Run::share_keys() const
{
  const string id= mode == Run_Mode::online ? keys.mac_id() : keys.wait_for_mac_id();
  if (id == "none")
    {
      throw runtime_error("shares cannot be stored or read before the MAC keys are proven");
    }
  return id;
}

void Material_Run::mark_key(const vector<gfp> &MacK) const
{
  if (!guards_keys())
    {
      return;
    }
  if (access(key_mark(me).c_str(), F_OK) == 0)
    {
      // The new line in front ends a line that a power cut left unfinished
      write_synced(burned_keys(me), "\n" + read_all(key_mark(me)) + "\n", O_APPEND);
      sync_data_folder();
    }
  replace_synced(key_mark(me), key_tags(MacK, true));
}

void Material_Run::check_key(const vector<gfp> &MacK) const
{
  if (!guards_keys())
    {
      return;
    }
  // Held until this process ends. Without it a second run could pass the checks below before the first one fails
  const string lock= "Data/MaterialKey-" + to_string(me) + ".lock";
  int fd= open(lock.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0600);
  if (fd < 0)
    {
      throw file_error(lock);
    }
  if (flock(fd, LOCK_EX | LOCK_NB) != 0)
    {
      throw runtime_error("another run of this player uses the keys in Data/: wait until it ends");
    }
  const string new_keys= "A failed check can reveal them. Make new ones: python2 Scripts/install-mac-key.py " + to_string(me) +
                         " --new, or --replace with a new share from the dealers (MD-Files/offline-online.md, \"New keys after a failed run\")";
  // Some key in Data/ is in the file
  auto holds_key= [&](const string &name) {
    const string known= "\n" + read_all(name) + "\n";
    istringstream tags(key_tags(MacK, false));
    for (string tag; getline(tags, tag);)
      {
        if (known.find("\n" + tag + "\n") != string::npos)
          {
            return true;
          }
      }
    return false;
  };
  if (access(burned_keys(me).c_str(), F_OK) == 0 && holds_key(burned_keys(me)))
    {
      throw runtime_error("the MAC keys or choice bits in Data/ were used by an earlier run that did not end cleanly. " + new_keys);
    }
  if (access(key_mark(me).c_str(), F_OK) == 0 && (read_all(key_mark(me)).empty() || holds_key(key_mark(me))))
    {
      throw runtime_error("a run with the MAC keys or choice bits in Data/ did not end cleanly. " + new_keys);
    }
}

/* The key of the OT based sharing comes from the choice bits. Normally the thread that makes
 * shared bits sets it; an online run has no such thread. The size of an aBit needs it too.
 */
void Material_Run::prepare_choicebits()
{
  if (Share::SD.Etype != HSS)
    {
      return;
    }
  const string name= Choicebits::get_config_file_name(me);
  if (mode != Run_Mode::online)
    {
      // Setup makes this file, empty, only for full threshold
      int fd= open(name.c_str(), O_WRONLY | O_CREAT, 0600);
      if (fd < 0)
        {
          throw file_error(name);
        }
      close(fd);
      if (!keys.open_base_OTs(me))
        {
          if (!read_all(name).empty())
            {
              cout << name << ": new choice bits, as no base OTs are stored with the old ones. Garbled circuits, daBits and batches made with those are not used any more" << endl;
              replace_synced(name, "");
            }
          PRNG G;
          G.ReSeed(0);
          Choicebits::create_from_config_file(me, G); // fills an empty file
          keys.no_base_OTs_yet(me);
        }
    }
  const auto bits= Choicebits::read_from_config_file(me);
  if (bits->to_vector().empty())
    {
      throw runtime_error(name + " is missing or empty: a batch needs the choice bits it was made with");
    }
  choicebits= bits->to_string();
  if (mode == Run_Mode::all)
    {
      return; // the OT threads set the key, unless -dOT switches them off
    }
  gf2n::init_field(OT_comp_sec);
  gf2n Delta= Delta_from_choicebits(bits->to_vector());
  aBit::set_nplayers(Share::SD.M.nplayers(), me, Delta);
}

// Everything that one player can check alone. settings: what must be equal on all players
void Material_Run::prepare(const SystemData &SD, const vector<gfp> &MacK, unsigned int threads, const string &program, string &settings)
{
  const bool fake= SD.fake_offline || SD.fake_sacrifice;
  keys.open(me, mode == Run_Mode::online ? mock : fake, fhe_key_hash);
  if (memory == "old" && Share::SD.nmacs > 0 && (memory_keys != keys.mac_id() || memory_keys == "none"))
    {
      throw runtime_error("Data/Memory-P" + to_string(me) + " was made under other MAC keys, or by a version that did not keep them: a player "
                          "that changed its key could read the secrets in it. Start with -memory empty (MD-Files/keys-between-runs.md)");
    }
  // What all players must have from the same earlier run, or none of them. Needs the choice bits
  auto bindings= [&]() {
    if (Share::SD.nmacs > 0 && keys.mac_id() == "none" && (keys.base_OT_id() != "none" || had_binding(MacK)))
      {
        throw runtime_error("Data/MacBinding-" + to_string(me) + " is missing, but the keys in Data/ were used with one. All players need new keys: "
                            "python2 Scripts/install-mac-key.py <player> --new (MD-Files/keys-between-runs.md)");
      }
    return "encrypted MAC keys " + keys.mac_id() + "\nbase OTs " + keys.base_OT_id() + "\n";
  };
  if (mode == Run_Mode::all)
    {
      prepare_choicebits();
      check_key(MacK);
      settings= "threads " + to_string(threads) + "\nmode all\nmemory " + memory + "\nprogram " + hex(Hash(program)) + "\n" + bindings();
      return;
    }
  if (return_share_zero || return_triple_zero || return_dabit_zero || ignore_share_db_count || ignore_dabit_db_count ||
      ignore_triple_db_count || reuse_circuit_zero || return_dpf_zero)
    {
      throw runtime_error("-mode offline and -mode online need a build with every test switch of src/config.h set to 0");
    }
#ifdef DETERMINISTIC
  throw runtime_error("-mode offline and -mode online need a build without -DDETERMINISTIC: it has no randomness");
#endif
  if (mode == Run_Mode::offline && fake && !mock)
    {
      throw runtime_error("Data/NetworkData.txt asks for a fake offline phase: material that protects nothing. "
                          "For a test, add -mock-material");
    }
  prepare_choicebits();
  check_key(MacK);
  store= Material_Store::create_from_config_file(me);
  for (const auto &c : circuits)
    {
      if (!Global_Circuit_Store.exists(c.first))
        {
          throw runtime_error("-circuits: there is no circuit " + to_string(c.first));
        }
      if (max(Base_Garbled_Circuit::size(Global_Circuit_Store.get(c.first), SD.n), circuits_block_size) > store->max_block_size())
        {
          throw runtime_error("circuit " + to_string(c.first) + " does not fit in one MySQL packet (max_allowed_packet, at most 64 MB is used): store in files");
        }
    }

  if (wants_dpfs() && (SD.n != 2 || Share::SD.type != Full))
    {
      throw runtime_error("-dpfs and -dpf-masks are for two players with full threshold");
    }
  if (!dpfs.empty() && (dpfs.begin()->first < 1 || dpfs.rbegin()->first > DPF_Item::max_table_n))
    {
      throw runtime_error("-dpfs: the players can make items of 1 to " + to_string(DPF_Item::max_table_n) + " bits");
    }
  if (wants_dpfs() && circuits_block_size > store->max_block_size()) // all players must cut the items into the same blocks
    {
      throw runtime_error("blocks of DPF items do not fit in one MySQL packet: raise max_allowed_packet to 6 MB or more, or store in files");
    }
  for (const auto &c : shuffles)
    {
      if (c.first < 2 || c.first > 65536)
        {
          throw runtime_error("-shuffles: shuffles are for 2 to 65536 elements");
        }
      // the blocks of make_and_store_shuffles have at most 40000 shares, or one item
      for (unsigned int i= 0; i < SD.n; i++)
        {
          if (max(shuffle_size(c.first), (size_t) 40000) * Share::size(i) > store->max_block_size())
            {
              throw runtime_error("-shuffles: a block for " + to_string(c.first) + " elements does not fit in one MySQL packet: raise max_allowed_packet, or store in files");
            }
        }
    }

  ostringstream s;
  s << "threads " << threads << "\n";
  if (mode == Run_Mode::offline)
    {
      mock= fake;
      s << "mode offline\nmock " << mock << "\nfake " << SD.fake_offline << " " << SD.fake_sacrifice << "\namounts";
      for (unsigned int a : amounts)
        {
          s << " " << a;
        }
      for (const auto &c : circuits)
        {
          s << " " << c.first << ":" << c.second;
        }
      s << "\nDPF " << dpf_masks;
      for (const auto &c : dpfs)
        {
          s << " " << c.first << ":" << c.second;
        }
      s << "\nshuffles";
      for (const auto &c : shuffles)
        {
          s << " " << c.first << ":" << c.second;
        }
      s << "\nFHE factories " << fhe_factories << "\n"
        << bindings()
        << make_header("0", SD.n, threads, mock);
    }
  else
    {
      string tag, header= store->open_batch(batch, tag);
      unsigned int stored= header_number(header, "threads");
      bool stored_mock= header_number(header, "mock") != 0;
      if (header != make_header(batch, SD.n, stored, stored_mock))
        {
          throw runtime_error("batch " + batch + " was made for other players, another Data/SharingData.txt or by another version of Player.x");
        }
      if (stored_mock != mock)
        {
          throw runtime_error(stored_mock ? "batch " + batch + " is mock material, which protects nothing. For a test, add -mock-material" : "-mock-material given, but batch " + batch + " is not mock material");
        }
      string expected= add_binding(make_tag(header, MacK, choicebits, false));
      if (tag.size() != expected.size() || CRYPTO_memcmp(tag.data(), expected.data(), tag.size()) != 0)
        {
          throw runtime_error("batch " + batch + " was not made by this player with the MAC keys now in Data/");
        }
      store->set_key(block_key());
      if (threads > stored)
        {
          throw runtime_error("the program needs " + to_string(threads) + " threads, batch " + batch + " was made for " + to_string(stored));
        }
      s << "mode online\nmemory " << memory << "\nencrypted MAC keys " << keys.mac_id() << "\n"
        << header << "program " << hex(Hash(program)) << "\nleft " << store->positions() << "\n";
    }
  settings= s.str();
}

void Material_Run::start(unsigned int my_number, const SystemData &SD, SSL_CTX *ctx, const vector<unsigned int> &portnum,
                         const vector<gfp> &MacK, unsigned int threads, const string &program)
{
  if (mode == Run_Mode::all && !guards_keys())
    {
      return;
    }
  me= my_number;
  string settings;
  exception_ptr problem;
  try
    {
      prepare(SD, MacK, threads, program, settings);
    }
  catch (const exception &e)
    {
      cerr << "Player " << me << " cannot start: " << e.what() << endl;
      problem= current_exception(); // tell the others first, so they do not wait
      settings.clear();
    }

  if (mode != Run_Mode::all || problem)
    {
      signal(SIGALRM, too_late);
      alarm(connect_limit);
    }
  int ssocket;
  vector<vector<vector<int>>> csockets(1, vector<vector<int>>(SD.n, vector<int>(1)));
  Get_Connections(ssocket, csockets, portnum, me, SD, 0);
  {
    Player P(me, SD, 0, ctx, csockets[0], MacK, 0);
    vector<string> all= send_and_collect(P, settings);
    if (problem)
      {
        rethrow_exception(problem);
      }
    for (unsigned int i= 0; i < all.size(); i++)
      {
        if (all[i].empty())
          {
            throw runtime_error("player " + to_string(i) + " cannot start: see its own message");
          }
        if (all[i] != settings)
          {
            istringstream mine(settings), other(all[i]);
            string a, b;
            while (getline(mine, a) && getline(other, b) && a == b)
              {
              }
            const bool other_keys= a.find("encrypted MAC keys") == 0 || a.find("base OTs") == 0;
            throw runtime_error("player " + to_string(i) + " has other settings: '" + b + "', here '" + a + "'" +
                                (other_keys ? ". The keys do not belong together: all players need new ones (MD-Files/keys-between-runs.md)" : ""));
          }
      }

    if (mode == Run_Mode::offline)
      {
        uint8_t id[16];
        Create_Random_Seed(id, sizeof(id), P, 0);
        batch= hex(string((char *) id, sizeof(id)));
        string header= make_header(batch, SD.n, threads, mock);
        batch_tag= make_tag(header, MacK, choicebits, true);
        store->begin_batch(batch, header, batch_tag);
        store->set_key(block_key());
      }
    if (mode != Run_Mode::all)
      {
        cout << "Batch " << batch << (mock ? " (MOCK MATERIAL, NOT SECURE)" : "") << endl;
      }

    // The main connections use the same port. Nobody may connect while an old server socket is open
    close(ssocket);
    ssocket= -1;
    send_and_collect(P, "closed");
  }
  Close_Connections(ssocket, csockets, me);
}

void Material_Run::start_mock(unsigned int player, const SystemData &SD, const vector<gfp> &MacK, unsigned int threads, const string &batch_id)
{
  me= player;
  mode= Run_Mode::offline;
  mock= true;
  batch= batch_id;
  keys.open(me, true, "");
  prepare_choicebits();
  check_key(MacK);
  store= Material_Store::create_from_config_file(me);
  const string header= make_header(batch, SD.n, threads, mock);
  batch_tag= make_tag(header, MacK, choicebits, true);
  store->begin_batch(batch, header, batch_tag);
  store->set_key(block_key());
  mark_key(MacK);
}

void Material_Run::connected(const vector<gfp> &MacK)
{
  alarm(0);
  mark_key(MacK);
  if (mode == Run_Mode::online)
    {
      store->begin_use();
    }
}

void Material_Run::put(unsigned int type, unsigned int part, unsigned int thread, vector<list<Share> *> lists, list<gfp> *clear)
{
  const size_t total= lists[0]->size(), share_size= Share::size(me);
  for (auto *l : lists)
    {
      if (l->size() != total)
        {
          throw bad_value();
        }
    }
  if (clear != NULL && clear->size() != total)
    {
      throw bad_value();
    }
  for (size_t done= 0; done < total;)
    {
      Material_Block block;
      block.items= min(total - done, (size_t) items_per_block);
      block.data.resize(block.items * (lists.size() * share_size + (clear ? gfp::size() : 0)));
      uint8_t *at= (uint8_t *) &block.data[0];
      for (unsigned int i= 0; i < block.items; i++)
        {
          for (auto *l : lists)
            {
              at+= l->front().output(at);
              l->pop_front();
            }
          if (clear)
            {
              at+= clear->front().output(at);
              clear->pop_front();
            }
        }
      store->put({type, part, thread}, block);
      done+= block.items;
    }
  store->put_done();
}

Material_Block Material_Run::next_block(unsigned int type, unsigned int part, unsigned int thread, size_t item_size)
{
  Material_Block block;
  if (!store->take({type, part, thread}, block))
    {
      throw runtime_error("batch " + batch + " has no more " + material_name(type) + " for thread " + to_string(thread) +
                          (type == MATERIAL_MASK ? ", player " + to_string(part) : type == MATERIAL_CIRCUIT ? ", circuit " + to_string(part) : type == MATERIAL_DPF ? ", " + to_string(part) + " bits" : type == MATERIAL_SHUFFLE ? ", " + to_string(part) + " elements" : "") + ": make a larger one with -mode offline");
    }
  if (item_size != 0 && block.data.size() != block.items * item_size) // 0: the caller checks it
    {
      throw runtime_error("a stored block has the wrong length");
    }
  return block;
}

void Material_Run::take(unsigned int type, unsigned int part, unsigned int thread, vector<list<Share> *> lists, list<gfp> *clear)
{
  const Material_Block block= next_block(type, part, thread, lists.size() * Share::size(me) + (clear ? gfp::size() : 0));
  const uint8_t *at= (const uint8_t *) block.data.data();
  for (unsigned int i= 0; i < block.items; i++)
    {
      for (auto *l : lists)
        {
          if (*at != me)
            {
              throw runtime_error("a stored block belongs to another player");
            }
          Share s(me);
          at+= s.input(at);
          l->push_back(s);
        }
      if (clear)
        {
          gfp v;
          at+= v.input(at);
          clear->push_back(v);
        }
    }
}

void Material_Run::put_triples(unsigned int thread, list<Share> &a, list<Share> &b, list<Share> &c)
{
  put(MATERIAL_TRIPLE, 0, thread, {&a, &b, &c}, NULL);
}

void Material_Run::put_squares(unsigned int thread, list<Share> &a, list<Share> &b)
{
  put(MATERIAL_SQUARE, 0, thread, {&a, &b}, NULL);
}

void Material_Run::put_bits(unsigned int thread, list<Share> &b)
{
  put(MATERIAL_BIT, 0, thread, {&b}, NULL);
}

void Material_Run::put_masks(unsigned int thread, unsigned int owner, list<Share> &a, list<gfp> &clear)
{
  put(MATERIAL_MASK, owner, thread, {&a}, owner == me ? &clear : NULL);
}

void Material_Run::put_mod2(unsigned int thread, list<vector<Share2>> &t)
{
  while (!t.empty())
    {
      Material_Block block;
      block.items= min(t.size(), (size_t) items_per_block);
      block.data.resize(block.items * 3 * share2_size(me));
      uint8_t *at= (uint8_t *) &block.data[0];
      for (unsigned int i= 0; i < block.items; i++)
        {
          for (unsigned int j= 0; j < 3; j++)
            {
              at+= t.front().at(j).output(at);
            }
          t.pop_front();
        }
      store->put({MATERIAL_MOD2, 0, thread}, block);
    }
  store->put_done();
}

void Material_Run::take_mod2(unsigned int thread, list<vector<Share2>> &t)
{
  const Material_Block block= next_block(MATERIAL_MOD2, 0, thread, 3 * share2_size(me));
  const uint8_t *at= (const uint8_t *) block.data.data();
  for (unsigned int i= 0; i < block.items; i++)
    {
      vector<Share2> v(3, Share2(me));
      for (Share2 &s : v)
        {
          if (*at != me)
            {
              throw runtime_error("a stored block belongs to another player");
            }
          at+= s.input(at);
        }
      t.push_back(v);
    }
}

// SBit is Share2, or aBit on sets with OT.
template<class SBit>
void Material_Run::put_pairs(unsigned int thread, const vector<Share> &bp, const vector<SBit> &b2, size_t size2)
{
  if (bp.size() != b2.size())
    {
      throw bad_value();
    }
  for (size_t done= 0; done < bp.size();)
    {
      Material_Block block;
      block.items= min(bp.size() - done, (size_t) items_per_block);
      block.data.resize(block.items * (Share::size(me) + size2));
      uint8_t *at= (uint8_t *) &block.data[0];
      for (unsigned int i= 0; i < block.items; i++, done++)
        {
          at+= bp[done].output(at);
          at+= b2[done].output(at);
        }
      store->put({MATERIAL_DABIT, 0, thread}, block);
    }
  store->put_done();
}

template<class SBit>
void Material_Run::take_pairs(unsigned int thread, vector<Share> &bp, vector<SBit> &b2, size_t size2, const SBit &one)
{
  const Material_Block block= next_block(MATERIAL_DABIT, 0, thread, Share::size(me) + size2);
  const uint8_t *at= (const uint8_t *) block.data.data();
  bp.assign(block.items, Share(me));
  b2.assign(block.items, one);
  for (unsigned int i= 0; i < block.items; i++)
    {
      if (*at != me)
        {
          throw runtime_error("a stored block belongs to another player");
        }
      at+= bp[i].input(at);
      at+= b2[i].input(at);
    }
}

void Material_Run::put_daBits(unsigned int thread, const vector<Share> &bp, const vector<Share2> &b2)
{
  put_pairs(thread, bp, b2, share2_size(me));
}

void Material_Run::put_daBits(unsigned int thread, const vector<Share> &bp, const vector<aBit> &b2)
{
  put_pairs(thread, bp, b2, aBit::size());
}

void Material_Run::take_daBits(unsigned int thread, vector<Share> &bp, vector<Share2> &b2)
{
  take_pairs(thread, bp, b2, share2_size(me), Share2(me));
}

void Material_Run::take_daBits(unsigned int thread, vector<Share> &bp, vector<aBit> &b2)
{
  take_pairs(thread, bp, b2, aBit::size(), aBit());
}

void Material_Run::put_aBits(unsigned int thread, list<aBit> &b)
{
  while (!b.empty())
    {
      Material_Block block;
      block.items= min(b.size(), (size_t) items_per_block);
      block.data.resize(block.items * aBit::size());
      uint8_t *at= (uint8_t *) &block.data[0];
      for (unsigned int i= 0; i < block.items; i++)
        {
          at+= b.front().output(at);
          b.pop_front();
        }
      store->put({MATERIAL_ABIT, 0, thread}, block);
    }
  store->put_done();
}

void Material_Run::take_aBits(unsigned int thread, list<aBit> &b)
{
  const Material_Block block= next_block(MATERIAL_ABIT, 0, thread, aBit::size());
  const uint8_t *at= (const uint8_t *) block.data.data();
  for (unsigned int i= 0; i < block.items; i++)
    {
      b.emplace_back();
      at+= b.back().input(at);
    }
}

void Material_Run::put_aANDs(unsigned int thread, list<aTriple> &t)
{
  while (!t.empty())
    {
      Material_Block block;
      block.items= min(t.size(), (size_t) items_per_block);
      block.data.resize(block.items * 3 * aBit::size());
      uint8_t *at= (uint8_t *) &block.data[0];
      for (unsigned int i= 0; i < block.items; i++)
        {
          for (const aBit *b : {&t.front().x, &t.front().y, &t.front().z})
            {
              at+= b->output(at);
            }
          t.pop_front();
        }
      store->put({MATERIAL_AAND, 0, thread}, block);
    }
  store->put_done();
}

void Material_Run::take_aANDs(unsigned int thread, list<aTriple> &t)
{
  const Material_Block block= next_block(MATERIAL_AAND, 0, thread, 3 * aBit::size());
  const uint8_t *at= (const uint8_t *) block.data.data();
  for (unsigned int i= 0; i < block.items; i++)
    {
      t.emplace_back();
      for (aBit *b : {&t.back().x, &t.back().y, &t.back().z})
        {
          at+= b->input(at);
        }
    }
}

void Material_Run::put_circuits(unsigned int thread, unsigned int number, const Material_Block &garbled)
{
  store->put({MATERIAL_CIRCUIT, number, thread}, garbled);
  store->put_done();
}

string Material_Run::take_circuit(unsigned int thread, unsigned int number, size_t size)
{
  return take_item(MATERIAL_CIRCUIT, number, thread, size);
}

string Material_Run::take_item(unsigned int type, unsigned int part, unsigned int thread, size_t size)
{
  static thread_local map<pair<unsigned int, unsigned int>, Material_Block> open_blocks; // by type and part
  Material_Block &block= open_blocks[make_pair(type, part)];
  if (block.data.empty())
    {
      block= next_block(type, part, thread, size);
    }
  string item= block.data.substr(block.data.size() - size);
  block.data.resize(block.data.size() - size);
  return item;
}

void Material_Run::put_shuffles(unsigned int thread, unsigned int n, const Material_Block &block)
{
  store->put({MATERIAL_SHUFFLE, n, thread}, block);
  store->put_done();
}

string Material_Run::take_shuffle(unsigned int thread, unsigned int n, size_t size)
{
  return take_item(MATERIAL_SHUFFLE, n, thread, size);
}

void Material_Run::put_dpfs(unsigned int type, unsigned int n, unsigned int thread, const vector<string> &items)
{
  const size_t limit= circuits_block_size;
  Material_Block block= {0, ""};
  for (const string &item : items)
    {
      if (block.items == items_per_block || (block.items > 0 && block.data.size() + item.size() > limit))
        {
          store->put({type, n, thread}, block);
          block= {0, ""};
        }
      block.data+= item;
      block.items++;
    }
  if (block.items > 0)
    {
      store->put({type, n, thread}, block);
    }
  store->put_done();
}

string Material_Run::take_dpfs(unsigned int type, unsigned int n, unsigned int thread)
{
  return next_block(type, n, thread, 0).data;
}

void Material_Run::take_triples(unsigned int thread, list<Share> &a, list<Share> &b, list<Share> &c)
{
  take(MATERIAL_TRIPLE, 0, thread, {&a, &b, &c}, NULL);
}

void Material_Run::take_squares(unsigned int thread, list<Share> &a, list<Share> &b)
{
  take(MATERIAL_SQUARE, 0, thread, {&a, &b}, NULL);
}

void Material_Run::take_bits(unsigned int thread, list<Share> &b)
{
  take(MATERIAL_BIT, 0, thread, {&b}, NULL);
}

void Material_Run::take_masks(unsigned int thread, unsigned int owner, list<Share> &a, list<gfp> &clear)
{
  take(MATERIAL_MASK, owner, thread, {&a}, owner == me ? &clear : NULL);
}

void Material_Run::refuse_online(const char *instruction) const
{
  if (mode == Run_Mode::online)
    {
      throw runtime_error(string(instruction) + " cannot be used with -mode online: it makes material, or loads it from outside the batch");
    }
}

void Material_Run::finish()
{
  if (mode != Run_Mode::offline)
    {
      Material_Use::print();
    }
  if (mode != Run_Mode::all)
    {
      if (Share::SD.Etype == HSS && aBit::get_Delta() != Delta_from_choicebits(Choicebits::read_from_config_file(me)->to_vector()))
        {
          throw runtime_error("the OT set-up used other choice bits than Data/ holds: this batch cannot be used");
        }
      if (mode == Run_Mode::offline)
        {
          store->set_tag(add_binding(batch_tag));
        }
      store->end_clean();
    }
  if (guards_keys())
    {
      if (unlink(key_mark(me).c_str()) != 0)
        {
          throw file_error(key_mark(me));
        }
      sync_data_folder();
    }
  if (mode == Run_Mode::all)
    {
      return;
    }
  cout << "Batch " << batch << (mode == Run_Mode::offline ? " is ready. It holds, per thread:" : " can be used again. Left, per thread:") << endl;
  for (const auto &l : store->left())
    {
      cout << "  thread " << l.first.thread << ": " << l.second.items << " " << material_name(l.first.type)
           << material_part(l.first.type, l.first.part) << endl;
    }
}
