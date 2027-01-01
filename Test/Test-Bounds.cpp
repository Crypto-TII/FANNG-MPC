/* Checks for #45: byte decoders with a top byte of 128 or more, Split_Lists on a list that is
 * too short, a schedule file cut short, a program name without a slash, and the
 * max_mod_sz_too_small message. Old code: undefined behaviour, a crash or an endless loop
 * (an alarm stops it after 10 seconds).
 * Build and run: make -C Test Test-Bounds.x && Test/Test-Bounds.x */

#include "Exceptions/Exceptions.h"
#include "LSSS/Share.h"
#include "Online/Schedule.h"
#include "Tools/int.h"
#include "Tools/parse.h"
#include "Tools/util_containers.h"
#include <fstream>
#include <iostream>
#include <sys/stat.h>
#include <unistd.h>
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

void write(const string &path, const string &text)
{
  ofstream f(path);
  f << text;
}

int main()
{
  alarm(10);

  gfp::init_field(bigint("340282366920938463463374607431768211507"));

  uint8_t bytes[4]= {0x01, 0x02, 0x03, 0x80};
  check(BYTES_TO_INT(bytes) == (int) 0x80030201u, "BYTES_TO_INT with a top byte of 0x80");
  stringstream s(string("\x80\x00\x00\x01", 4));
  check(get_int(s) == (int) 0x80000001u, "get_int with a top byte of 0x80");

  list<gfp> two(2);
  list<gfp> front;
  check(throws([&]() { Split_Lists(front, two, 3); }), "Split_Lists asks for 3 of 2: error");
  check(two.size() == 2, "Split_Lists leaves the list as it was");

  check(string(max_mod_sz_too_small(4).what()).find("in this case: 4") != string::npos,
        "max_mod_sz_too_small message");

  mkdir("bounds", 0755);
  write("bounds/bounds-0.bc", "");
  write("bounds/bounds.sch", "1\n1\nbounds-0\n1 0\n"); // no closing 0
  Schedule cut;
  check(throws([&]() { cut.Load_Programs("bounds"); }), "schedule without its closing 0: error");
  write("bounds/bounds.sch", "1\n1\nbounds-0\n1 0\n0\ncompile\n");
  Schedule ok;
  check(!throws([&]() { ok.Load_Programs("bounds"); }) && ok.name == "bounds" && ok.Sch.size() == 1,
        "well-formed schedule, program name without a slash");

  remove("bounds/bounds-0.bc");
  remove("bounds/bounds.sch");
  rmdir("bounds");

  cout << (fails ? "FAILED" : "PASS") << endl;
  return fails != 0;
}
