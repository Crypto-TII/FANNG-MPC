/* Check for #44: the buddy allocator of Memory never hands out overlapping blocks, and after
 * everything is freed the whole memory can be allocated again. Old code: Delete could erase the
 * wrong free block when merging buddies. With libstdc++ the old code also passes, so this is a guard.
 * Build and run: make -C Test Test-Memory.x && Test/Test-Memory.x */

#include "Math/Integer.h"
#include "Processor/Memory.h"
#include <iostream>
#include <map>
#include <algorithm>
#include <random>
#include <vector>
using namespace std;

unsigned int block(unsigned int sz) // the allocator rounds up to a power of two
{
  unsigned int b= 1;
  while (b < sz)
    b<<= 1;
  return b;
}

int main()
{
  Memory<Integer> mem;
  mem.initialize(0);
  unsigned int total= mem.size();

  // Free list order [2, 5, 3] at size 1: merging 2 and 3 erases index 0 then index 2, which no
  // longer exists after the first erase.
  vector<unsigned int> eight;
  for (int i= 0; i < 8; i++)
    eight.push_back(mem.New(1));
  sort(eight.begin(), eight.end());
  unsigned int b= eight[0];
  bool consecutive= b % 8 == 0 && eight[7] == b + 7;
  cout << (consecutive ? "ok   " : "FAIL ") << "eight blocks of size 1 are consecutive" << endl;
  for (unsigned int k : {2, 5, 3})
    mem.Delete(b + k);
  for (unsigned int k : {0, 1, 4, 6, 7})
    mem.Delete(b + k);
  bool whole_after_order= false;
  try
    {
      unsigned int p= mem.New(total);
      whole_after_order= p == 0;
      mem.Delete(p);
    }
  catch (exception &)
    {
    }
  cout << (whole_after_order ? "ok   " : "FAIL ") << "free order 2, 5, 3: whole memory free again" << endl;

  mt19937 rng(41);
  map<unsigned int, unsigned int> live; // start -> rounded size
  int overlaps= 0;
  for (int step= 0; step < 20000; step++)
    {
      if (live.empty() || rng() % 2)
        {
          unsigned int sz= 1 + rng() % 300;
          unsigned int p= mem.New(sz);
          unsigned int end= p + block(sz);
          auto next= live.lower_bound(p);
          if (next != live.end() && next->first < end)
            overlaps++;
          if (next != live.begin() && prev(next)->first + prev(next)->second > p)
            overlaps++;
          live[p]= block(sz);
        }
      else
        {
          auto it= next(live.begin(), rng() % live.size());
          mem.Delete(it->first);
          live.erase(it);
        }
    }
  for (auto &b : live)
    mem.Delete(b.first);

  bool whole= false;
  try
    {
      whole= mem.New(total) == 0;
    }
  catch (exception &)
    {
    }
  cout << (overlaps == 0 ? "ok   " : "FAIL ") << "no overlapping blocks (" << overlaps << ")" << endl;
  cout << (whole ? "ok   " : "FAIL ") << "whole memory free again after freeing everything" << endl;
  bool pass= overlaps == 0 && whole && consecutive && whole_after_order;
  cout << (pass ? "PASS" : "FAILED") << endl;
  return !pass;
}
