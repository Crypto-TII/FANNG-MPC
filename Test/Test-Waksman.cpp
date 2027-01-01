/* Control bits of Waksman networks (#103), for check-waksman.py: it applies them with the network of the compiler.
 * Lines "bits <permutation> <bits>", then "draws <n> <draws of uniform_permutation(n)>".
 * Build and run: make -C Test Test-Waksman.x && Test/Test-Waksman.x | python2 Test/check-waksman.py */

#include "Processor/Waksman.h"

#include <algorithm>
#include <iostream>
#include <numeric>

static void print(const vector<unsigned int> &permutation)
{
  cout << "bits ";
  for (unsigned int x : permutation)
    {
      cout << x << ",";
    }
  cout << " .";
  for (uint8_t b : waksman_bits(permutation))
    {
      cout << int(b);
    }
  cout << "\n";
}

int main()
{
  PRNG G;
  G.ReSeed(0);
  for (unsigned int n= 1; n <= 6; n++)
    {
      vector<unsigned int> permutation(n);
      iota(permutation.begin(), permutation.end(), 0);
      do
        {
          print(permutation);
        }
      while (next_permutation(permutation.begin(), permutation.end()));
    }
  for (unsigned int n : {7, 8, 9, 15, 16, 17, 31, 33, 100, 128, 1000, 1023, 1024, 1025})
    {
      for (int i= 0; i < 20; i++)
        {
          print(uniform_permutation(n, G));
        }
    }
  for (unsigned int n : {3, 4, 5})
    {
      cout << "draws " << n << " ";
      for (int i= 0; i < 60000; i++)
        {
          for (unsigned int x : uniform_permutation(n, G))
            {
              cout << x;
            }
          cout << ",";
        }
      cout << "\n";
    }
}
