/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Material_Use.h"
#include "config.h"
#include <algorithm>
#include <iostream>

thread_local Material_Use material_use;

namespace
{
mutex reports_mutex;
map<unsigned int, map<pair<unsigned int, unsigned int>, unsigned long>> reports; // by thread
} // namespace

void Material_Use::report(unsigned int thread)
{
  lock_guard<mutex> guard(reports_mutex);
  reports[thread]= taken;
}

void Material_Use::print()
{
  // An offline run makes the same amount for every thread, and masks for every player
  map<unsigned int, unsigned long> most;
  map<unsigned int, unsigned long> circuits, dpfs, shuffles; // by part
  cout << "Material used, per thread:" << endl;
  for (const auto &r : reports)
    {
      for (const auto &t : r.second)
        {
          const unsigned int type= t.first.first, part= t.first.second;
          cout << "  thread " << r.first << ": " << t.second << " " << material_name(type) << material_part(type, part) << endl;
          unsigned long &m= type == MATERIAL_CIRCUIT ? circuits[part] : type == MATERIAL_DPF ? dpfs[part] : type == MATERIAL_SHUFFLE ? shuffles[part] : most[type];
          m= max(m, t.second);
        }
    }
  if (most.empty() && circuits.empty() && dpfs.empty() && shuffles.empty())
    {
      cout << "  none" << endl;
      return;
    }
  if (return_share_zero || return_triple_zero || return_dabit_zero || reuse_circuit_zero || return_dpf_zero)
    {
      cout << "This test build uses zeros or repeated circuits in some places, which are not counted: a real run can need more" << endl;
      return;
    }
  cout << "Offline run for this program: -mode offline -max " << most[MATERIAL_TRIPLE] << "," << most[MATERIAL_SQUARE] << ","
       << most[MATERIAL_BIT] << " -maxI " << most[MATERIAL_MASK];
  for (const auto &o : {make_pair(MATERIAL_MOD2, "-mod2"), make_pair(MATERIAL_DABIT, "-dabits"),
                        make_pair(MATERIAL_ABIT, "-abits"), make_pair(MATERIAL_AAND, "-aands"), make_pair(MATERIAL_DPF_MASK, "-dpf-masks")})
    {
      if (most[o.first] > 0)
        {
          cout << " " << o.second << " " << most[o.first];
        }
    }
  for (const auto &o : {make_pair(" -circuits ", &circuits), make_pair(" -dpfs ", &dpfs), make_pair(" -shuffles ", &shuffles)})
    {
      const char *before= o.first;
      for (const auto &c : *o.second)
        {
          cout << before << c.first << ":" << c.second;
          before= ",";
        }
    }
  cout << endl;
}
