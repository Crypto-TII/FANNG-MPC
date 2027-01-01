/* Check for #51: Circuit::sort gives exactly the gate order of the quadratic
 * sort it replaces (kept here), on the circuits of Circuits/Bristol, shuffled.
 * Build and run from the repository root:
 *   make -C Test Test-Circuit-Sort.x && Test/Test-Circuit-Sort.x */

#include "GC/Circuit.h"
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
using namespace std;

bool is_ok(const Circuit &C, unsigned int g, const vector<bool> &used)
{
  unsigned int num= C.get_GateType(g) == MAND ? 2 * C.MAND_Gate_Size(g) : cnt_numI(C.get_GateType(g));
  for (unsigned int i= 0; i < num; i++)
    {
      if (!used[C.Gate_Wire_In(g, i)])
        {
          return false;
        }
    }
  return true;
}

// The old sort: put the first gate that can go next at place i
void old_sort(Circuit &C)
{
  vector<bool> used(C.get_nWires());
  unsigned int cnt= 0;
  for (unsigned int i= 0; i < C.num_inputs(); i++)
    {
      for (unsigned int j= 0; j < C.num_iWires(i); j++)
        {
          used[cnt++]= true;
        }
    }
  for (unsigned int i= 0; i < C.get_nGates(); i++)
    {
      unsigned int j= i;
      while (!is_ok(C, j, used))
        {
          j++;
        }
      if (i != j)
        {
          C.swap_gate(i, j);
        }
      if (C.get_GateType(i) == MAND)
        {
          for (unsigned int k= 0; k < C.MAND_Gate_Size(i); k++)
            {
              used[C.Gate_Wire_Out(i, k)]= true;
            }
        }
      else
        {
          used[C.Gate_Wire_Out(i)]= true;
        }
    }
  C.recompute_map();
}

string text(const Circuit &C)
{
  stringstream s;
  s << C;
  return s.str();
}

int main()
{
  int fails= 0;
  mt19937 rng(51);
  for (const char *name : {"adder64", "sub64", "mult64", "neg64", "zero_equal", "aes_128",
                           "FP-add", "less_than_eq"})
    {
      Circuit C;
      ifstream inpf("Circuits/Bristol/" + string(name) + ".txt");
      if (inpf.fail())
        {
          throw file_error(name);
        }
      inpf >> C;
      for (int merged= 0; merged < 2; merged++)
        {
          if (merged)
            {
              C.merge_AND_gates();
              C.sort(true); // aborts if the order is wrong
            }
          // light to heavy shuffles; the old sort is too slow for a full one on big circuits
          for (unsigned int swaps : {0u, 10u, 100u})
            {
              Circuit A= C;
              for (unsigned int i= 0; i < swaps; i++)
                {
                  A.swap_gate(rng() % A.get_nGates(), rng() % A.get_nGates());
                }
              Circuit B= A;
              A.sort();
              old_sort(B);
              if (text(A) != text(B))
                {
                  fails++;
                  cout << "FAIL " << name << " merged " << merged << " swaps " << swaps << endl;
                }
            }
        }
    }
  cout << (fails ? "FAIL" : "PASS") << " (" << fails << " failures)" << endl;
  return fails ? 1 : 0;
}
