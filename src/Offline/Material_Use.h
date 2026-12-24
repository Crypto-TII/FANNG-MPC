/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef MATERIAL_USE_H
#define MATERIAL_USE_H

#include "Material_Store.h"
#include <map>

/* Counts what a program takes, to say how much an offline run must make for it.
 * Every online thread has its own counts, so counting needs no lock.
 */
class Material_Use
{
  int making= 0; // more than 0: this thread makes material, and what that takes does not count
  map<pair<unsigned int, unsigned int>, unsigned long> taken; // (type, part) -> items

public:
  void count(unsigned int type, unsigned int part, unsigned long items)
  {
    if (making == 0)
      {
        taken[make_pair(type, part)]+= items;
      }
  }

  // Called once by each online thread, when it ends
  void report(unsigned int thread);

  // For all threads: what each took, and the options for an offline run
  static void print();

  friend struct Making_Material;
};

extern thread_local Material_Use material_use;

// While it exists, this thread makes material
struct Making_Material
{
  Making_Material()
  {
    material_use.making++;
  }
  ~Making_Material()
  {
    material_use.making--;
  }
};

#endif
