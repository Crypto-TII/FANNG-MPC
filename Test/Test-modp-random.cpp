/* Check for #51: random values and conversions to modp work on limbs, not on
 * bigint temporaries. They must give the same values as the bigint versions
 * and take the same bytes from the PRNG.
 * Build and run: make -C Test Test-modp-random.x && Test/Test-modp-random.x */

#include "Math/modp.h"
#include <iostream>
using namespace std;

// The conversion as it was before, on bigints; gives the limbs in a
bigint old_to_modp(const bigint &source, const bigint &p, int t)
{
  bigint xx= source % p;
  if (xx < 0)
    {
      xx+= p;
    }
  bigint R= bigint(1) << (64 * t); // Montgomery form is x * R mod p
  return (xx * R) % p;
}

bigint raw_limbs(const modp &a, int t)
{
  bigint x= 0;
  for (int i= t - 1; i >= 0; i--)
    {
      x= (x << 64) + a.get()[i];
    }
  return x;
}

int main()
{
  int fails= 0;
  vector<bigint> primes= {bigint(11), bigint("18446744073709551557"), bigint("18446744073709551629"),
                          bigint("340282366920938463463374607431768211507"),
                          bigint("340282366920938463463374607431768211297")};
  PRNG G;
  uint8_t seed[SEED_SIZE]= {5, 1};
  G.SetSeedFromRandom(seed);
  for (int bits : {65, 100, 121, 128, 129, 185, 192, 193, 255, 256, 300, 383})
    { // primes with leading bits and bytes of every kind
      bigint p= (bigint(1) << (bits - 1)) + randomBnd(G, bigint(1) << (bits - 2));
      mpz_nextprime(p.get_mpz_t(), p.get_mpz_t());
      primes.push_back(p);
    }

  for (const bigint &p : primes)
    {
      Zp_Data ZpD(p);
      int t= ZpD.get_t();

      // Same values from the same stream
      PRNG A, B;
      seed[2]++;
      A.SetSeedFromRandom(seed);
      B.SetSeedFromRandom(seed);
      for (int i= 0; i < 50000; i++)
        {
          modp a;
          a.randomize(A, ZpD);
          if (raw_limbs(a, t) != randomBnd(B, p))
            {
              fails++;
            }
        }
      if (A.get_word() != B.get_word())
        {
          fails++;
          cout << "The PRNG is not at the same place, p= " << p << endl;
        }

      // Conversions
      vector<bigint> xs= {0, 1, p - 1, p, p + 1, 2 * p, p / 2, p * p, bigint(1) << 64, (bigint(1) << 64) - 1,
                          bigint(1) << (64 * t), (bigint(1) << (64 * t)) - 1, bigint(1) << (64 * t - 64),
                          bigint(1) << (64 * 14 - 1), bigint(1) << (64 * 14), (bigint(1) << 2000) + 12345};
      for (int i= 0; i < 20000; i++)
        {
          xs.push_back(randomBnd(G, bigint(1) << (1 + i % 1100)));
        }
      for (const bigint &x : xs)
        for (const bigint &y : {x, bigint(-x)})
          {
            modp a;
            to_modp(a, y, ZpD);
            bigint back;
            a.to_bigint(back, ZpD);
            bigint want= y % p;
            if (want < 0)
              {
                want+= p;
              }
            if (raw_limbs(a, t) != old_to_modp(y, p, t) || back != want)
              {
                fails++;
                cout << "FAIL x= " << y << " p= " << p << endl;
              }
          }

      // Addition around the carry and the reduction
      for (const bigint &x : xs)
        {
          modp a, b, c;
          to_modp(a, x, ZpD);
          to_modp(b, p - 1 - (x % 3), ZpD);
          Add(c, a, b, ZpD);
          // the result may be written over an operand
          modp a1= a, b1= b, d= a;
          Add(a1, a1, b, ZpD);
          Add(b1, a, b1, ZpD);
          Add(d, d, d, ZpD);
          bigint want= (raw_limbs(a, t) + raw_limbs(b, t)) % p;
          if (raw_limbs(c, t) != want || raw_limbs(a1, t) != want || raw_limbs(b1, t) != want ||
              raw_limbs(d, t) != (2 * raw_limbs(a, t)) % p)
            {
              fails++;
            }
        }
    }
  cout << (fails ? "FAIL" : "PASS") << " (" << fails << " failures)" << endl;
  return fails ? 1 : 0;
}
