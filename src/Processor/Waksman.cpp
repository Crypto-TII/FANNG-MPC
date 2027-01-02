/*
Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Waksman.h"

#include <numeric>

/* The network for n elements has a switch on the inputs 2k and 2k+1 for every k, two networks of half the size for
 * the even and for the odd places, and a switch on the outputs 2k and 2k+1 for every k. If n is even, the last output
 * switch is not needed. If n is odd, the last element has no switch and goes through the even half.
 * Everything stays in place: at depth l, with s= 2^l, subnetwork o < s has the places o, o+s, o+2s, ...
 */

// Switches on the inputs at distance s: the i with i+s < n and i & s = 0
static unsigned int input_switches(unsigned int n, unsigned int s)
{
  unsigned int rest= n % (2 * s);
  return n / (2 * s) * s + (rest > s ? rest - s : 0);
}

// The same on the outputs, without the last one of every subnetwork with an even number of places
static unsigned int output_switches(unsigned int n, unsigned int s)
{
  unsigned int longer= n % s; // so many subnetworks have n/s+1 places, the others n/s
  return input_switches(n, s) - (n / s % 2 == 0 ? s - longer : longer);
}

unsigned int waksman_size(unsigned int n)
{
  unsigned int size= 0;
  for (unsigned int s= 1; s < n; s*= 2)
    {
      size+= input_switches(n, s) + output_switches(n, s);
    }
  return size;
}

vector<uint8_t> waksman_bits(vector<unsigned int> permutation)
{
  const unsigned int n= permutation.size();
  vector<uint8_t> bits(waksman_size(n));
  // permutation[o + s * a] is where input a of subnetwork o leaves it
  vector<unsigned int> next(n), from(n);
  vector<int8_t> side(n); // the half an input goes through: 0 even, 1 odd, -1 not known yet
  unsigned int first= 0, last= bits.size();
  for (unsigned int s= 1; s < n; s*= 2)
    {
      last-= output_switches(n, s); // the output layers come in the opposite order
      for (unsigned int o= 0; o < s; o++)
        {
          const unsigned int m= (n - o + s - 1) / s;
          for (unsigned int a= 0; a < m; a++)
            {
              from[permutation[o + s * a]]= a;
              side[a]= -1;
            }
          // What leaves at y comes through half c. Its neighbour at the input then needs the other half, and
          // whatever leaves next to that neighbour needs half c again, until the chain closes or has no neighbour.
          auto follow= [&](unsigned int y, int c) {
            while (y < m && side[from[y]] < 0)
              {
                const unsigned int a= from[y];
                side[a]= c;
                if ((a ^ 1) >= m)
                  {
                    return;
                  }
                side[a ^ 1]= 1 - c;
                y= permutation[o + s * (a ^ 1)] ^ 1;
              }
          };
          follow(m - 1, m % 2 == 0);
          for (unsigned int y= 0; y < m; y++)
            {
              follow(y, 0);
            }
          for (unsigned int k= 0; k < m / 2; k++)
            {
              bits[first + k * s + o]= side[2 * k];
              if (2 * k + 2 < m || m % 2 == 1)
                {
                  bits[last + k * s + o]= side[from[2 * k]];
                }
            }
          for (unsigned int a= 0; a < m; a++)
            {
              next[o + s * (a / 2 * 2 + side[a])]= permutation[o + s * a] / 2;
            }
        }
      first+= input_switches(n, s);
      permutation.swap(next);
    }
  return bits;
}

vector<unsigned int> uniform_permutation(unsigned int n, PRNG &G)
{
  vector<unsigned int> permutation(n);
  iota(permutation.begin(), permutation.end(), 0);
  for (unsigned int i= n; i-- > 1;)
    {
      unsigned int mask= i, j;
      for (int shift= 1; shift < 32; shift*= 2)
        {
          mask|= mask >> shift;
        }
      do
        {
          j= G.get_uint() & mask;
        }
      while (j > i); // no remainder: that would not be uniform
      swap(permutation[i], permutation[j]);
    }
  return permutation;
}
