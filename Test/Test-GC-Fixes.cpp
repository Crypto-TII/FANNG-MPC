/* Checks for #43: the circuit store releases its mutex when a check fails and marks a circuit
 * loaded only once it is in; the serializer handles a circuit without AND gates (empty tables).
 * Old code: a second failing check deadlocks (an alarm stops it after 10 seconds), and the
 * serializer reads values[0] of an empty table.
 * Build and run from the repository root: make -C Test Test-GC-Fixes.x && Test/Test-GC-Fixes.x */

#include "GC/Base_Circuits.h"
#include "GC/Garbled_Circuit_Serializer.h"
#include "OT/aBit.h"
#include <iostream>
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

int main()
{
  alarm(10);

  Base_Circuits store;
  check(throws([&]() { store.check(5); }), "unknown circuit number: error");
  check(throws([&]() { store.check(5); }), "unknown circuit number again: error, no deadlock");

  store.loaded[8]= false;
  store.location[8]= "Circuits/Bristol/no-such-circuit.txt";
  check(throws([&]() { store.check(8); }), "missing circuit file: error");
  check(store.loaded[8] == false && store.Circuits.count(8) == 0, "missing circuit file: not marked loaded");

  store.loaded[9]= false;
  store.location[9]= "Circuits/Bristol/FP-add.txt";
  check(!throws([&]() { store.check(9); }) && store.loaded[9] && store.Circuits.count(9) == 1, "circuit loads");

  typedef Garbled_Circuit_Serializer<aBit> S;
  check(S::gf2n_matrix_as_text_matrix({}).empty() && S::text_matrix_as_gf2n_matrix({}).empty(),
        "empty 2D tables");
  vector<vector<vector<vector<gf2n>>>> no_and_gates(2); // two parties, no AND gate tables
  auto text= S::g2fn_4D_matrix_as_4D_text_matrix(no_and_gates);
  auto back= S::text_4D_matrix_as_4D_gf2n_matrix(text);
  check(text.size() == 2 && text[0].empty() && back.size() == 2 && back[1].empty(), "4D tables without AND gates");

  cout << (fails ? "FAILED" : "PASS") << endl;
  return fails != 0;
}
