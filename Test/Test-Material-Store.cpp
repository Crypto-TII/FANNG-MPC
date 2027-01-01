/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

/* Stored offline material: a block comes back once, in order, also after a restart, and a batch is
 * refused when a run on it did not end cleanly.
 * Without arguments it uses files. With "mysql" it uses the database of Data/StorageConfig-P0.txt.
 */
#include "Offline/Material_Store.h"
#include "Exceptions/Exceptions.h"
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <unistd.h>

int bad= 0;

void check(bool ok, const string &what)
{
  cout << (ok ? "ok: " : "FAIL: ") << what << endl;
  bad+= !ok;
}

bool throws(function<void()> f, const string &part)
{
  try
    {
      f();
    }
  catch (exception &e)
    {
      return string(e.what()).find(part) != string::npos;
    }
  return false;
}

int main(int argc, char **argv)
{
  bool mysql= argc > 1 && string(argv[1]) == "mysql";
  unsigned int player= mysql ? 0 : 987655;
  string config= "Data/StorageConfig-P" + to_string(player) + ".txt";
  char folder[]= "/tmp/material-XXXXXX";
  if (!mysql)
    {
      if (mkdtemp(folder) == NULL)
        {
          return 2;
        }
      ofstream(config) << "Storage_type=FileSystem\nFile_system_storage_directory=" << folder << "\n";
    }

  char id[17];
  snprintf(id, sizeof(id), "%016lx", (unsigned long) time(NULL) * 1000 + getpid() % 1000);
  const Material_Slot triples= {MATERIAL_TRIPLE, 0, 0}, masks= {MATERIAL_MASK, 1, 2};
  string raw("\0\n=ab\xff", 6), tag;
  auto make= [&]() { return Material_Store::create_from_config_file(player); };
  {
    auto s= make();
    s->begin_batch(id, "header\nline 2\n", "tag");
    for (unsigned int i= 0; i < 12; i++) // past 9: the order is by number, not by name
      {
        s->put(triples, {i + 1, raw + to_string(i)});
      }
    s->put(masks, {7, "m"});
    check(throws([&] { make()->open_batch(id, tag); }, "another process"), "a second process is refused");
  }
  check(throws([&] { make()->open_batch(id, tag); }, "'new'"), "a batch that was not finished is refused");
  string id2= string(id) + "2";
  {
    auto s= make();
    s->begin_batch(id2, "header\nline 2\n", "tag");
    for (unsigned int i= 0; i < 12; i++)
      {
        s->put(triples, {i + 1, raw + to_string(i)});
      }
    s->put(masks, {7, "m"});
    s->set_tag("final tag");
    s->end_clean();
  }
  Material_Block b;
  string before;
  {
    auto s= make();
    check(s->open_batch(id2, tag) == "header\nline 2\n" && tag == "final tag", "header and tag come back");
    check(throws([&] { s->take(triples, b); }, "in use"), "nothing is taken before the batch is marked");
    s->begin_use();
    bool ok= true;
    for (unsigned int i= 0; i < 10; i++)
      {
        ok= ok && s->take(triples, b) && b.items == i + 1 && b.data == raw + to_string(i);
      }
    check(ok, "blocks come back whole and in order");
    before= s->positions();
    s->end_clean();
  }
  {
    auto s= make();
    s->open_batch(id2, tag);
    check(s->positions() == before, "positions stay over a restart: " + before);
    s->begin_use();
    check(s->take(triples, b) && b.data == raw + "10", "a restart goes on after the last block taken");
    check(s->take(triples, b) && !s->take(triples, b), "nothing comes back after the last block");
    check(s->take(masks, b) && b.items == 7 && b.data == "m", "slots do not mix");
    check(!s->take({MATERIAL_BIT, 0, 0}, b), "an empty slot gives nothing");
    // no end_clean: as after a crash or a failed check
  }
  check(throws([&] { make()->open_batch(id2, tag); }, "'in use'"), "a batch whose run did not end cleanly is refused");
  check(throws([&] { make()->open_batch("../x", tag); }, "0-9"), "a batch id cannot name a path");
  check(throws([&] { make()->open_batch("abc", tag); }, "no stored batch"), "an unknown batch is refused");

  if (!mysql)
    {
      remove(config.c_str());
    }
  return bad != 0;
}
