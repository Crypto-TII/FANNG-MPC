/* Checks for #42: file IO reports a missing file or an unopened channel instead of crashing,
 * writes all output when the program never closes the channel, and Database::close can run twice.
 * Build and run from the repository root: make -C Test Test-IO-Fixes.x && Test/Test-IO-Fixes.x */

#include "Input_Output/Database.h"
#include "Input_Output/Input_Output_FS.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <sys/stat.h>
using namespace std;

int fails= 0;
void check(bool ok, const string &what)
{
  cout << (ok ? "ok   " : "FAIL ") << what << endl;
  if (!ok)
    fails++;
}

template<class F>
bool throws(F f)
{
  try
    {
      f();
    }
  catch (exception &)
    {
      return true;
    }
  return false;
}

// open_channel asks on cin for the direction and the file under Data/
void answer(const string &text, stringstream &in)
{
  in.clear();
  in.str(text);
  cin.rdbuf(in.rdbuf());
}

int main()
{
  auto saved= cin.rdbuf();
  stringstream in;
  mkdir("Data", 0755);
  {
    Input_Output_FS io;
    io.init(true);
    answer("i\nno-such-input-file.txt\n", in);
    check(throws([&]() { io.open_channel(41); }), "missing input file: error");
    check(throws([&]() { io.public_input_int(42); }), "input on a channel that is not open: error");
    check(throws([&]() { io.public_output_int(1, 43); }), "output on a channel that is not open: error");
    answer("o\nTest-IO-Fixes.out\n", in);
    io.open_channel(44);
    io.public_output_int(424242, 44); // never closed
  }
  cin.rdbuf(saved);
  ifstream out("Data/Test-IO-Fixes.out");
  string text((istreambuf_iterator<char>(out)), istreambuf_iterator<char>());
  check(text.find("424242") != string::npos, "output written without CLOSE_CHANNEL");
  remove("Data/Test-IO-Fixes.out");

  Database never_opened;
  check(!throws([&]() { never_opened.close(); never_opened.close(); }) && !never_opened.is_open(),
        "Database::close twice without a connection");
  check(throws([&]() { never_opened.save_cint(0, 1, "5"); }), "Database write without a connection: error");
  check(throws([&]() { never_opened.read_cint(0, 1, 0); }), "Database read without a connection: error");

  cout << (fails ? "FAILED" : "PASS") << endl;
  return fails != 0;
}
