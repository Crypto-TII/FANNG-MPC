/* Check for #44: the buddy allocator of Memory never hands out overlapping blocks, and after
 * everything is freed the whole memory can be allocated again. Old code: Delete could erase the
 * wrong free block when merging buddies. With libstdc++ the old code also passes, so this is a guard.
 * Check for #50: the memory is allocated when written to. Unwritten entries give the default value, the
 * size does not change, and threads can read while other threads make the memory grow.
 * Build and run: make -C Test Test-Memory.x && Test/Test-Memory.x */

#include "Math/Integer.h"
#include "Processor/Memory.h"
#include <iostream>
#include <map>
#include <algorithm>
#include <random>
#include <sstream>
#include <sys/resource.h>
#include <thread>
#include <vector>
using namespace std;

unsigned int block(unsigned int sz) // the allocator rounds up to a power of two
{
  unsigned int b= 1;
  while (b < sz)
    b<<= 1;
  return b;
}

long peak_kb()
{
  struct rusage u;
  getrusage(RUSAGE_SELF, &u);
  return u.ru_maxrss;
}

bool out_of_bounds(Memory<Integer> &mem, unsigned int i, bool write)
{
  try
    {
      if (write)
        mem.write(i, Integer(1), 0);
      else
        mem.read(i, 0);
    }
  catch (memory_out_of_bounds &)
    {
      return true;
    }
  return false;
}

bool test_growth()
{
  bool pass= true;
  auto check= [&pass](bool ok, const char *what) {
    cout << (ok ? "ok   " : "FAIL ") << what << endl;
    pass= pass && ok;
  };

  Memory<Integer> mem;
  mem.set_default(Integer(7)); // not zero, to tell an unwritten entry from a cleared one
  long before= peak_kb();
  mem.initialize(0);
  unsigned int total= mem.size();
  check(total == 1U << REGINT_MEMSIZE, "size is the one of config.h");

  bool unwritten= true;
  for (unsigned int i= 0; i < total; i++)
    unwritten= unwritten && mem.read(i, 0).get() == 7;
  check(unwritten, "every unwritten entry reads as the default value");

  mem.write(0, Integer(1), 0);
  mem.write(5000, Integer(2), 0);
  mem.write(total - 1, Integer(3), 0);
  check(peak_kb() - before < (long) (total * sizeof(Integer) / 2048), "three writes do not allocate the whole memory");
  bool sparse= mem.size() == (int) total;
  for (unsigned int i= 0; i < total; i++)
    {
      long want= i == 0 ? 1 : i == 5000 ? 2 : i == total - 1 ? 3 : 7;
      sparse= sparse && mem.read(i, 0).get() == want;
    }
  check(sparse, "a write changes one entry and nothing else");

  bool cap= true;
  for (unsigned int i : {total, total + 5000, 0xFFFFFFFFU})
    cap= cap && out_of_bounds(mem, i, false) && out_of_bounds(mem, i, true);
  check(cap && mem.size() == (int) total, "reads and writes past the end are refused");

  // Each thread writes its own entries, so all of them make the same blocks at the same time, and
  // reads entries which nobody writes. References from before the growth must stay valid.
  const unsigned int T= 8, first= 1 << 20, len= 1 << 20;
  const Integer &old_written= mem.read(5000, 0), &old_unwritten= mem.read(first, 0);
  vector<int> bad(T, 0);
  vector<thread> threads;
  for (unsigned int t= 0; t < T; t++)
    threads.emplace_back([&, t]() {
      for (unsigned int i= first; i < first + len; i+= T + 1)
        {
          mem.write(i + t + 1, Integer(i + t), 0);
          if (mem.read(i + t + 1, 0).get() != (long) (i + t) || mem.read(i, 0).get() != 7 || mem.read(5000, 0).get() != 2)
            bad[t]++;
        }
    });
  for (auto &th : threads)
    th.join();
  bool all= old_written.get() == 2 && old_unwritten.get() == 7;
  for (unsigned int t= 0; t < T; t++)
    {
      all= all && bad[t] == 0;
      for (unsigned int i= first; i < first + len; i+= T + 1)
        all= all && mem.read(i + t + 1, 0).get() == (long) (i + t);
    }
  check(all, "eight threads grow, write and read at the same time");

  stringstream ss, again;
  ss << mem;
  string dump= ss.str();
  Memory<Integer> copy;
  copy.set_default(Integer(0));
  copy.initialize(0);
  ss >> copy;
  again << copy;
  check(again.str() == dump && copy.read(5000, 0).get() == 2 && copy.read(1, 0).get() == 7, "a memory dump can be read back");

  mem.clear_memory();
  bool cleared= true;
  for (unsigned int i= 0; i < total; i++)
    cleared= cleared && mem.read(i, 0).get() == 0;
  check(cleared, "clear_memory sets every entry to zero, also the unwritten ones");
  return pass;
}

int main()
{
  bool growth= test_growth();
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
  bool pass= growth && overlaps == 0 && whole && consecutive && whole_after_order;
  cout << (pass ? "PASS" : "FAILED") << endl;
  return !pass;
}
