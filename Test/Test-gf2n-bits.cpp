/*
Copyright (c) 2026, Technology Innovation Institute, Abu Dhabi.
All rights reserved.
*/

/* gf2n::set_bit must set and clear every bit below 128 and touch no other bit.
 * Build: g++ -O2 -maes -mpclmul -msse4.1 -I src Test/Test-gf2n-bits.cpp src/Math/gf2n.cpp src/Math/bigint.cpp ... (see the evidence script)
 */
#include "Math/gf2n.h"
#include <cstdio>

int main()
{
  int failures= 0;
  for (int h= 0; h < 128; h++)
    {
      gf2n x;
      x.assign_zero();
      x.set_bit(h, 1);
      for (int j= 0; j < 128; j++)
        {
          if (x.get_bit(j) != (j == h))
            {
              failures++;
            }
        }
      x.set_bit(h, 0);
      for (int j= 0; j < 128; j++)
        {
          if (x.get_bit(j) != 0)
            {
              failures++;
            }
        }
    }
  printf("%s: set_bit/get_bit, %d wrong bits over 128 positions\n", failures ? "FAIL" : "PASS", failures);
  return failures != 0;
}
