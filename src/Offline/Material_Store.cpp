/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Material_Store.h"
#include "DatabaseControllers/MySQL_Controller.h"
#include "Tools/Storage_Config.h"
#include <cppconn/prepared_statement.h>
#include <dirent.h>
#include <fcntl.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

namespace
{
const char *STATE_NEW= "new";
const char *STATE_READY= "ready";
const char *STATE_IN_USE= "in use";

void check_batch_id(const string &id)
{
  if (id.empty() || id.size() > 64 || id.find_first_not_of("0123456789abcdef") != string::npos)
    {
      throw runtime_error("a batch id holds only the characters 0-9 and a-f");
    }
}

const size_t nonce_size= 12, tag_size= 16;

typedef unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> Cipher;

const unsigned char *bytes(const string &s)
{
  return (const unsigned char *) s.data();
}

// nonce, encrypted data, tag. The place is not stored: only the same one opens the block
string seal(const string &key, const string &place, const string &data)
{
  string sealed(nonce_size + data.size() + tag_size, 0);
  unsigned char *out= (unsigned char *) &sealed[0];
  Cipher c(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
  int n= 0;
  if (!c || RAND_bytes(out, nonce_size) != 1 ||
      EVP_EncryptInit_ex(c.get(), EVP_aes_256_gcm(), NULL, bytes(key), out) != 1 ||
      EVP_EncryptUpdate(c.get(), NULL, &n, bytes(place), place.size()) != 1 ||
      EVP_EncryptUpdate(c.get(), out + nonce_size, &n, bytes(data), data.size()) != 1 || (size_t) n != data.size() ||
      EVP_EncryptFinal_ex(c.get(), out + nonce_size + n, &n) != 1 ||
      EVP_CIPHER_CTX_ctrl(c.get(), EVP_CTRL_GCM_GET_TAG, tag_size, out + nonce_size + data.size()) != 1)
    {
      throw runtime_error("could not encrypt a block of material");
    }
  return sealed;
}

string unseal(const string &key, const string &place, const string &sealed)
{
  const string refused= "a stored block was changed, or moved from another place";
  if (sealed.size() < nonce_size + tag_size)
    {
      throw runtime_error(refused);
    }
  string data(sealed.size() - nonce_size - tag_size, 0), tag= sealed.substr(sealed.size() - tag_size);
  Cipher c(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
  int n= 0;
  unsigned char none[16];
  if (!c || EVP_DecryptInit_ex(c.get(), EVP_aes_256_gcm(), NULL, bytes(key), bytes(sealed)) != 1 ||
      EVP_DecryptUpdate(c.get(), NULL, &n, bytes(place), place.size()) != 1 ||
      EVP_DecryptUpdate(c.get(), (unsigned char *) &data[0], &n, bytes(sealed) + nonce_size, data.size()) != 1 ||
      EVP_CIPHER_CTX_ctrl(c.get(), EVP_CTRL_GCM_SET_TAG, tag_size, &tag[0]) != 1 ||
      EVP_DecryptFinal_ex(c.get(), none, &n) != 1)
    {
      throw runtime_error(refused);
    }
  return data;
}
} // namespace

const char *material_name(unsigned int type)
{
  switch (type)
    {
      case MATERIAL_TRIPLE:
        return "triples";
      case MATERIAL_SQUARE:
        return "squares";
      case MATERIAL_BIT:
        return "bits";
      case MATERIAL_MASK:
        return "input masks";
      case MATERIAL_MOD2:
        return "words of 64 mod-2 triples";
      case MATERIAL_DABIT:
        return "daBits";
      case MATERIAL_ABIT:
        return "shared random bits (OT)";
      case MATERIAL_AAND:
        return "AND triples (OT)";
      case MATERIAL_CIRCUIT:
        return "garbled circuits";
      case MATERIAL_MATRIX:
        return "matrix triples";
      case MATERIAL_DPF:
        return "DPF items";
      case MATERIAL_DPF_MASK:
        return "DPF masks";
      case MATERIAL_SHUFFLE:
        return "shuffles";
      default:
        throw bad_value();
    }
}

string material_part(unsigned int type, unsigned int part)
{
  switch (type)
    {
      case MATERIAL_MASK:
        return " of player " + to_string(part);
      case MATERIAL_CIRCUIT:
        return " of number " + to_string(part);
      case MATERIAL_MATRIX:
        return " of type " + to_string(part);
      case MATERIAL_DPF:
        return " of " + to_string(part) + " bits";
      case MATERIAL_SHUFFLE:
        return " of " + to_string(part) + " elements";
      default:
        return "";
    }
}

void Material_Store::set_key(const string &block_key)
{
  if (block_key.size() != 32)
    {
      throw bad_value();
    }
  key= block_key;
}

string Material_Store::place(const Material_Slot &slot, unsigned long number, unsigned int items) const
{
  if (key.empty())
    {
      throw runtime_error("the key of the stored blocks is not set");
    }
  ostringstream s;
  s << "batch " << batch << " player " << player << " type " << slot.type << " part " << slot.part << " thread "
    << slot.thread << " block " << number << " items " << items;
  return s.str();
}

void Material_Store::begin_batch(const string &batch_id, const string &header, const string &tag)
{
  check_batch_id(batch_id);
  batch= batch_id;
  lock(true);
  write_batch(header, tag, STATE_NEW);
}

void Material_Store::set_tag(const string &tag)
{
  lock_guard<mutex> guard(mtx);
  write_tag(tag);
}

void Material_Store::put(const Material_Slot &slot, const Material_Block &block)
{
  lock_guard<mutex> guard(mtx);
  const unsigned long number= next[slot]++;
  write_block(slot, number, {block.items, seal(key, place(slot, number, block.items), block.data)});
}

void Material_Store::put_done()
{
  lock_guard<mutex> guard(mtx);
  commit_blocks();
}

string Material_Store::open_batch(const string &batch_id, string &tag)
{
  check_batch_id(batch_id);
  batch= batch_id;
  lock(false);
  string header, state;
  if (!read_batch(header, tag, state))
    {
      throw runtime_error("no stored batch " + batch + " for player " + to_string(player));
    }
  if (state != STATE_READY)
    {
      throw runtime_error("batch " + batch + " is '" + state + "': a run on it did not end cleanly, so it cannot be used any more. " +
                          "Make a new batch; on sets with a MAC key also make new MAC keys (MD-Files/offline-online.md)");
    }
  for (const auto &l : list_blocks())
    {
      next[l.first]= l.second.first;
    }
  return header;
}

void Material_Store::begin_use()
{
  write_state(STATE_IN_USE);
  reading= true;
}

bool Material_Store::take(const Material_Slot &slot, Material_Block &block)
{
  lock_guard<mutex> guard(mtx);
  if (!reading)
    {
      throw runtime_error("material taken before the batch is marked as in use");
    }
  auto it= next.find(slot);
  if (it == next.end() || !take_block(slot, it->second, block))
    {
      return false;
    }
  block.data= unseal(key, place(slot, it->second, block.items), block.data);
  it->second++;
  return true;
}

map<Material_Slot, Material_Left> Material_Store::left()
{
  lock_guard<mutex> guard(mtx);
  return list_blocks();
}

string Material_Store::positions()
{
  ostringstream s;
  for (const auto &l : left())
    {
      s << l.first.type << "," << l.first.part << "," << l.first.thread << ":" << l.second.first << "+" << l.second.items << ";";
    }
  return s.str();
}

void Material_Store::end_clean()
{
  lock_guard<mutex> guard(mtx);
  if (!reading)
    {
      sync_blocks();
    }
  write_state(STATE_READY);
  reading= false;
}

/* MySQL: blocks are rows of authenticated_material, batches are rows of material_batch.
 * Both are InnoDB tables, so a take is on disk when its commit returns.
 */
class MySQL_Material_Store : public Material_Store
{
  MySQL_Controller controller;
  size_t max_packet;

  unique_ptr<sql::PreparedStatement> prepare(const string &query)
  {
    return unique_ptr<sql::PreparedStatement>(controller.connection->prepareStatement(query));
  }

  void set_slot(sql::PreparedStatement &s, unsigned int at, const Material_Slot &slot, unsigned long number)
  {
    s.setString(at, batch);
    s.setInt(at + 1, player);
    s.setInt(at + 2, slot.type);
    s.setInt(at + 3, slot.part);
    s.setInt(at + 4, slot.thread);
    s.setUInt64(at + 5, number);
  }

  static string encode(const string &data)
  {
    string text(4 * ((data.size() + 2) / 3) + 1, 0);
    int n= EVP_EncodeBlock((unsigned char *) &text[0], (const unsigned char *) data.data(), data.size());
    text.resize(n);
    return text;
  }

  static string decode(const string &text)
  {
    string data(3 * (text.size() / 4) + 1, 0);
    int n= EVP_DecodeBlock((unsigned char *) &data[0], (const unsigned char *) text.data(), text.size());
    if (n < 0)
      {
        throw runtime_error("a stored block is damaged");
      }
    // EVP_DecodeBlock counts the padding
    for (size_t i= text.size(); i > 0 && text[i - 1] == '='; i--)
      {
        n--;
      }
    data.resize(n);
    return data;
  }

public:
  MySQL_Material_Store(unsigned int player, const Storage_Config &c)
      : Material_Store(player),
        controller(c.get_mysql_url(), c.get_mysql_user(), c.get_mysql_password(), c.get_mysql_database())
  {
    unique_ptr<sql::Statement> s(controller.connection->createStatement());
    unique_ptr<sql::ResultSet> r(s->executeQuery(
        "SELECT COUNT(*) FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND ENGINE = 'InnoDB' "
        "AND TABLE_NAME IN ('material_batch', 'authenticated_material')"));
    r->next();
    if (r->getInt(1) != 2)
      {
        throw runtime_error("the database needs the current tables: run database/upgrade-material.sql on it");
      }
    // Any other value can lose the last commits in a power cut, and with them the erasing of used items
    r.reset(s->executeQuery("SELECT @@GLOBAL.innodb_flush_log_at_trx_commit"));
    r->next();
    if (r->getInt(1) != 1)
      {
        throw runtime_error("the MySQL server needs innodb_flush_log_at_trx_commit=1 to store offline material");
      }
    r.reset(s->executeQuery("SELECT @@GLOBAL.log_bin"));
    r->next();
    if (r->getInt(1) != 0)
      {
        cerr << "WARNING: the binary log of the MySQL server is on. It keeps a copy of material that was erased from the tables: "
                "who reads it and Data/ can read what was used. Switch it off (skip-log-bin), see MD-Files/offline-online.md" << endl;
      }
    r.reset(s->executeQuery("SELECT @@GLOBAL.max_allowed_packet"));
    r->next();
    max_packet= min((size_t) r->getInt64(1), (size_t) 64 << 20); // the client library stops at 64 MB
  }

  size_t max_block_size() const override
  {
    return max_packet / 4 * 3 - 4096; // stored as base64, in one statement
  }

protected:
  void lock(bool) override
  {
    // Waits 5 seconds: MySQL frees the lock of a process that just ended a moment later
    auto s= prepare("SELECT GET_LOCK(SHA1(CONCAT(DATABASE(), ?, '-', ?)), 5)");
    s->setString(1, batch);
    s->setInt(2, player);
    unique_ptr<sql::ResultSet> r(s->executeQuery());
    if (!r->next() || r->getInt(1) != 1)
      {
        throw runtime_error("batch " + batch + " is used by another process of this player");
      }
  }

  void write_batch(const string &header, const string &tag, const string &state) override
  {
    auto s= prepare("INSERT INTO material_batch (BATCH, PLAYER, HEADER, TAG, STATE) VALUES (?,?,?,?,?)");
    s->setString(1, batch);
    s->setInt(2, player);
    s->setString(3, header);
    s->setString(4, tag);
    s->setString(5, state);
    s->executeUpdate();
  }

  bool read_batch(string &header, string &tag, string &state) override
  {
    auto s= prepare("SELECT HEADER, TAG, STATE FROM material_batch WHERE BATCH = ? AND PLAYER = ?");
    s->setString(1, batch);
    s->setInt(2, player);
    unique_ptr<sql::ResultSet> r(s->executeQuery());
    if (!r->next())
      {
        return false;
      }
    header= r->getString(1);
    tag= r->getString(2);
    state= r->getString(3);
    return true;
  }

  void write_tag(const string &tag) override
  {
    write_column("TAG", tag);
  }

  void write_state(const string &state) override
  {
    write_column("STATE", state);
  }

  void write_column(const string &column, const string &value)
  {
    auto s= prepare("UPDATE material_batch SET " + column + " = ? WHERE BATCH = ? AND PLAYER = ?");
    s->setString(1, value);
    s->setString(2, batch);
    s->setInt(3, player);
    if (s->executeUpdate() != 1)
      {
        throw runtime_error("could not change the " + column + " of batch " + batch);
      }
  }

  void write_block(const Material_Slot &slot, unsigned long number, const Material_Block &block) override
  {
    auto s= prepare("INSERT INTO authenticated_material "
                    "(BATCH, PLAYER, MATERIAL_TYPE, PART, THREAD, BLOCK, ITEMS, MATERIAL, CHOICEBITS) VALUES (?,?,?,?,?,?,?,?,'')");
    set_slot(*s, 1, slot, number);
    s->setInt(7, block.items);
    s->setString(8, encode(block.data));
    // A commit waits for the disk. The batch is still "new", so many blocks can share one
    controller.connection->setAutoCommit(false);
    s->executeUpdate();
  }

  void commit_blocks() override
  {
    controller.connection->commit();
    controller.connection->setAutoCommit(true);
  }

  void sync_blocks() override
  {
    commit_blocks();
  }

  bool take_block(const Material_Slot &slot, unsigned long number, Material_Block &block) override
  {
    const string where= " WHERE BATCH = ? AND PLAYER = ? AND MATERIAL_TYPE = ? AND PART = ? AND THREAD = ? AND BLOCK = ?";
    auto s= prepare("SELECT ITEMS, MATERIAL FROM authenticated_material" + where);
    set_slot(*s, 1, slot, number);
    unique_ptr<sql::ResultSet> r(s->executeQuery());
    if (!r->next())
      {
        return false;
      }
    block.items= r->getInt(1);
    block.data= decode(r->getString(2));
    // autocommit: erased on disk when this returns
    auto d= prepare("DELETE FROM authenticated_material" + where);
    set_slot(*d, 1, slot, number);
    if (d->executeUpdate() != 1)
      {
        throw runtime_error("a stored block was taken by someone else");
      }
    return true;
  }

  map<Material_Slot, Material_Left> list_blocks() override
  {
    auto s= prepare("SELECT MATERIAL_TYPE, PART, THREAD, MIN(BLOCK), SUM(ITEMS) FROM authenticated_material "
                    "WHERE BATCH = ? AND PLAYER = ? GROUP BY MATERIAL_TYPE, PART, THREAD");
    s->setString(1, batch);
    s->setInt(2, player);
    unique_ptr<sql::ResultSet> r(s->executeQuery());
    map<Material_Slot, Material_Left> ans;
    while (r->next())
      {
        ans[{r->getUInt(1), r->getUInt(2), r->getUInt(3)}]= {(unsigned long) r->getUInt64(4), (unsigned long) r->getUInt64(5)};
      }
    return ans;
  }
};

/* Files: <directory>/Material-P<player>-<batch>/ holds the files "batch" and "state" and one file
 * per block, <type>-<part>-<thread>-<number>-<items>.
 */
class File_Material_Store : public Material_Store
{
  string directory;
  int lock_file= -1;
  map<Material_Slot, map<unsigned long, unsigned int>> blocks; // number -> items

  string folder() const
  {
    return directory + "/Material-P" + to_string(player) + "-" + batch;
  }

  static void fail(const string &what)
  {
    throw runtime_error("stored material: cannot " + what);
  }

  static void write_all(int fd, const char *data, size_t n)
  {
    while (n > 0)
      {
        ssize_t w= ::write(fd, data, n);
        if (w <= 0)
          {
            ::close(fd);
            fail("write a file");
          }
        data+= w;
        n-= w;
      }
  }

  void sync_folder() const
  {
    int fd= ::open(folder().c_str(), O_RDONLY | O_DIRECTORY);
    if (fd < 0 || fsync(fd) != 0)
      {
        fail("sync the folder");
      }
    ::close(fd);
  }

  // On disk when it returns; after a crash the old file or the new one is there, never a part
  void write_file(const string &name, const string &data) const
  {
    string path= folder() + "/" + name, part= path + ".part";
    int fd= ::open(part.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0)
      {
        fail("create a file in " + folder());
      }
    write_all(fd, data.data(), data.size());
    if (fsync(fd) != 0)
      {
        fail("sync a file");
      }
    ::close(fd);
    if (rename(part.c_str(), path.c_str()) != 0)
      {
        fail("rename a file");
      }
    sync_folder();
  }

  bool read_file(const string &name, string &data) const
  {
    ifstream f(folder() + "/" + name, ios::binary);
    if (!f)
      {
        return false;
      }
    ostringstream s;
    s << f.rdbuf();
    data= s.str();
    return true;
  }

  static string block_name(const Material_Slot &s, unsigned long number, unsigned int items)
  {
    return to_string(s.type) + "-" + to_string(s.part) + "-" + to_string(s.thread) + "-" + to_string(number) + "-" + to_string(items);
  }

public:
  File_Material_Store(unsigned int player, const Storage_Config &c)
      : Material_Store(player), directory(c.get_file_system_storage_directory())
  {
    if (directory.empty())
      {
        directory= ".";
      }
  }

  ~File_Material_Store() override
  {
    if (lock_file >= 0)
      {
        ::close(lock_file); // drops the lock
      }
  }

protected:
  void lock(bool create) override
  {
    if (create)
      {
        mkdir(folder().c_str(), 0700); // begin_batch refuses a folder that holds a batch
      }
    else if (access(folder().c_str(), F_OK) != 0)
      {
        throw runtime_error("no stored batch " + batch + " for player " + to_string(player));
      }
    lock_file= ::open((folder() + "/lock").c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (lock_file < 0)
      {
        fail("open " + folder());
      }
    if (flock(lock_file, LOCK_EX | LOCK_NB) != 0)
      {
        throw runtime_error("batch " + batch + " is used by another process of this player");
      }
    // which blocks there are: listed once, this process is the only one that changes them
    DIR *d= opendir(folder().c_str());
    if (d == NULL)
      {
        fail("list " + folder());
      }
    while (dirent *e= readdir(d))
      {
        Material_Slot s;
        unsigned long number;
        unsigned int items;
        int end= 0;
        if (sscanf(e->d_name, "%u-%u-%u-%lu-%u%n", &s.type, &s.part, &s.thread, &number, &items, &end) == 5 &&
            e->d_name[end] == 0)
          {
            blocks[s][number]= items;
          }
      }
    closedir(d);
  }

  void write_batch(const string &header, const string &tag, const string &state) override
  {
    string old;
    if (read_file("batch", old))
      {
        throw runtime_error("batch " + batch + " exists already");
      }
    write_file("state", state);
    write_file("batch", tag + "\n" + header);
  }

  bool read_batch(string &header, string &tag, string &state) override
  {
    string text;
    if (!read_file("batch", text) || !read_file("state", state))
      {
        return false;
      }
    size_t line= text.find('\n');
    if (line == string::npos)
      {
        fail("read the header");
      }
    tag= text.substr(0, line);
    header= text.substr(line + 1);
    return true;
  }

  void write_tag(const string &tag) override
  {
    string header, old, state;
    if (!read_batch(header, old, state))
      {
        fail("read the header");
      }
    write_file("batch", tag + "\n" + header);
  }

  void write_state(const string &state) override
  {
    write_file("state", state);
  }

  void write_block(const Material_Slot &slot, unsigned long number, const Material_Block &block) override
  {
    // Not synced one by one: the batch is still "new"
    int fd= ::open((folder() + "/" + block_name(slot, number, block.items)).c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0)
      {
        fail("create a file in " + folder());
      }
    write_all(fd, block.data.data(), block.data.size());
    if (::close(fd) != 0)
      {
        fail("write a file");
      }
    blocks[slot][number]= block.items;
  }

  void sync_blocks() override
  {
    int fd= ::open(folder().c_str(), O_RDONLY | O_DIRECTORY);
    if (fd < 0 || syncfs(fd) != 0)
      {
        fail("sync the blocks");
      }
    ::close(fd);
  }

  bool take_block(const Material_Slot &slot, unsigned long number, Material_Block &block) override
  {
    auto &mine= blocks[slot];
    auto it= mine.find(number);
    if (it == mine.end())
      {
        return false;
      }
    string name= block_name(slot, number, it->second), path= folder() + "/" + name;
    if (!read_file(name, block.data))
      {
        fail("read a block");
      }
    block.items= it->second;
    // overwrite, then remove; both on disk before the items are used
    int fd= ::open(path.c_str(), O_WRONLY);
    if (fd < 0)
      {
        fail("erase a block");
      }
    string zeros(block.data.size(), 0);
    write_all(fd, zeros.data(), zeros.size());
    if (fsync(fd) != 0 || unlink(path.c_str()) != 0)
      {
        fail("erase a block");
      }
    ::close(fd);
    sync_folder();
    mine.erase(it);
    return true;
  }

  map<Material_Slot, Material_Left> list_blocks() override
  {
    map<Material_Slot, Material_Left> ans;
    for (const auto &s : blocks)
      {
        if (s.second.empty())
          {
            continue;
          }
        Material_Left l= {s.second.begin()->first, 0};
        for (const auto &b : s.second)
          {
            l.items+= b.second;
          }
        ans[s.first]= l;
      }
    return ans;
  }
};

unique_ptr<Material_Store> Material_Store::create_from_config_file(unsigned int player)
{
  Storage_Config config(player);
  if (config.get_general_storage_type() == General_storage_type::MySQL_Storage_Type)
    {
      return unique_ptr<Material_Store>(new MySQL_Material_Store(player, config));
    }
  return unique_ptr<Material_Store>(new File_Material_Store(player, config));
}
