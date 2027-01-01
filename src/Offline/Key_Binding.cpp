/*
Copyright (c) 2026, Technology Innovation Institute, Abu Dhabi.
All rights reserved.
*/

#include "Key_Binding.h"
#include "LSSS/Share.h"
#include "OT/Choicebits.h"
#include "Tools/Crypto.h"
#include <fcntl.h>
#include <fstream>
#include <sstream>
#include <unistd.h>

const size_t hash_length= 64; // in hex

string hex(const string &bytes)
{
  const char digits[]= "0123456789abcdef";
  string s;
  for (unsigned char c : bytes)
    {
      s+= digits[c >> 4];
      s+= digits[c & 15];
    }
  return s;
}

string read_all(const string &name)
{
  ifstream f(name, ios::binary);
  if (!f)
    {
      throw file_error(name);
    }
  ostringstream s;
  s << f.rdbuf();
  return s.str();
}

void sync_data_folder()
{
  int fd= open("Data", O_RDONLY | O_DIRECTORY);
  if (fd < 0 || fsync(fd) != 0)
    {
      throw file_error("Data");
    }
  close(fd);
}

// Writes text and waits until it is on the disk
void write_synced(const string &name, const string &text, int flags)
{
  int fd= open(name.c_str(), O_WRONLY | O_CREAT | flags, 0600);
  if (fd < 0 || write(fd, text.data(), text.size()) != (ssize_t) text.size() || fsync(fd) != 0)
    {
      throw file_error(name);
    }
  close(fd);
}

// The file is renamed when it is complete, so it is never half written
void replace_synced(const string &name, const string &text)
{
  write_synced(name + ".new", text, O_TRUNC);
  rename_synced(name);
}

void rename_synced(const string &name)
{
  int fd= open((name + ".new").c_str(), O_RDONLY);
  if (fd < 0 || fsync(fd) != 0)
    {
      throw file_error(name + ".new");
    }
  close(fd);
  if (rename((name + ".new").c_str(), name.c_str()) != 0)
    {
      throw file_error(name);
    }
  sync_data_folder();
}

void Key_Binding::open(unsigned int player, bool fake_run, const string &fhe_key_hash)
{
  fake= fake_run;
  file.clear();
  if (fake || Share::SD.nmacs == 0)
    {
      return;
    }
  name= "Data/MacBinding-" + to_string(player);
  start= "version 1\nsharing " + hex(Hash(read_all("Data/SharingData.txt"))) + "\nFHE key " + hex(fhe_key_hash) + "\n";
  if (access(name.c_str(), F_OK) != 0)
    {
      return;
    }
  file= read_all(name);
  const size_t body= file.size() < hash_length ? 0 : file.size() - hash_length;
  if (file.compare(0, start.size(), start) != 0 || file.substr(body) != hex(Hash(file.substr(0, body))))
    {
      throw runtime_error(name + " is damaged, or was made with another Data/SharingData.txt or FHE key. All players need new MAC keys: "
                                 "python2 Scripts/install-mac-key.py <player> --new (MD-Files/keys-between-runs.md)");
    }
}

string Key_Binding::mac_id() const
{
  lock_guard<mutex> guard(lock);
  return fake ? "fake" : file.empty() ? "none" : file.substr(file.size() - hash_length);
}

string Key_Binding::wait_for_mac_id() const
{
  {
    unique_lock<mutex> guard(lock);
    saved.wait(guard, [&]() { return fake || !file.empty(); });
  }
  return mac_id();
}

bool Key_Binding::load(vector<Ciphertext> &ctx_macs, const FHE_Params &params) const
{
  if (file.empty())
    {
      return false;
    }
  ctx_macs.resize(Share::SD.nmacs, Ciphertext(params));
  unsigned long at= start.size();
  for (Ciphertext &c : ctx_macs)
    {
      at+= c.input(file, at);
    }
  return true;
}

void Key_Binding::save(const vector<Ciphertext> &ctx_macs)
{
  if (fake)
    {
      return;
    }
  string text= start;
  for (const Ciphertext &c : ctx_macs)
    {
      const unsigned long at= text.size();
      text.resize(at + c.size());
      c.output(text, at);
    }
  text+= hex(Hash(text));
  replace_synced(name, text);
  {
    lock_guard<mutex> guard(lock);
    file= text;
  }
  saved.notify_all();
}

const string ot_mark= "base-OTs";

bool Key_Binding::open_base_OTs(unsigned int player)
{
  ot_name= Choicebits::get_config_file_name(player);
  ot_id= "none";
  ot_seeds.clear();
  istringstream text(read_all(ot_name));
  string word, seeds;
  for (unsigned int i= 0; i < OT_comp_sec; i++)
    {
      text >> word;
    }
  if (!(text >> word >> ot_id) || word != ot_mark)
    {
      ot_id= "none";
      return false;
    }
  text >> seeds;
  if (ot_id != "none" && seeds.empty())
    {
      throw file_error(ot_name + " (the seeds of the base OTs are missing)");
    }
  for (size_t i= 0; i < seeds.size(); i+= 2)
    {
      ot_seeds+= (char) stoi(seeds.substr(i, 2), nullptr, 16);
    }
  return true;
}

void Key_Binding::write_base_OTs()
{
  const vector<int> bits= Choicebits::read_from_file(ot_name)->to_vector();
  string text;
  for (int b : bits)
    {
      text+= to_string(b) + "\n";
    }
  replace_synced(ot_name, text + ot_mark + " " + ot_id + " " + hex(ot_seeds) + "\n");
}

void Key_Binding::no_base_OTs_yet(unsigned int player)
{
  ot_name= Choicebits::get_config_file_name(player);
  ot_id= "none";
  ot_seeds.clear();
  write_base_OTs();
}

void Key_Binding::save_base_OTs(const string &id, const string &seeds)
{
  ot_id= hex(id);
  ot_seeds= seeds;
  write_base_OTs();
}
