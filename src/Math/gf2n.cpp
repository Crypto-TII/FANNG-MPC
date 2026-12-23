/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include "gf2n.h"

#include "Exceptions/Exceptions.h"

#include <emmintrin.h>
#include <stdint.h>
#include <wmmintrin.h>
#include <xmmintrin.h>

ostream &operator<<(ostream &s, const int128 &a)
{
  word *tmp= (word *) &a.a;
  s << hex;
  s.width(16);
  s.fill('0');
  s << tmp[1];
  s.width(16);
  s << tmp[0] << dec;
  return s;
}

int gf2n::n;
int gf2n::t1;
int gf2n::t2;
int gf2n::t3;
int gf2n::l0;
int gf2n::l1;
int gf2n::l2;
int gf2n::l3;
int128 gf2n::mask;
int128 gf2n::lowermask;
int128 gf2n::uppermask;

void gf2n::init_field(int nn)
{
  if (nn == 0)
    {
      nn= default_length();
      cerr << "Using GF(2^" << nn << ")" << endl;
    }

  if (nn != 128)
    {
      throw runtime_error("Compiled for GF(2^128) only");
    }

  // x^128 + x^7 + x^2 + x + 1
  n= nn;
  t1= 7;
  t2= 2;
  t3= 1;
  l0= 128 - n;
  l1= 128 + t1 - n;
  l2= 128 + t2 - n;
  l3= 128 + t3 - n;

  mask= _mm_set_epi64x(-1, -1);
  lowermask= _mm_set_epi64x((1LL << (64 - 7)) - 1, -1);
  uppermask= _mm_set_epi64x(((word) -1) << (64 - 7), 0);
}

void gf2n::reduce(int128 xh, int128 xl)
{
  // Deal with xh first
  a= xl;
  int128 upper, lower;
  upper= xh & uppermask;
  lower= xh & lowermask;
  // Upper part
  int128 tmp= 0;
  tmp^= (upper >> (n - t1 - l0));
  tmp^= (upper >> (n - t1 - l1));
  tmp^= (upper >> (n - t1 - l2));
  tmp^= (upper >> (n - t1 - l3));
  lower^= (tmp >> (l1));
  a^= (tmp << (n - l1));
  // Lower part
  a^= (lower << l0);
  a^= (lower << l1);
  a^= (lower << l2);
  a^= (lower << l3);
}

gf2n &gf2n::mul(const gf2n &x, const gf2n &y)
{
  __m128i res[2];
  memset(res, 0, sizeof(res));

  mul128(x.a.a, y.a.a, res, res + 1);

  reduce(res[1], res[0]);

  return *this;
}

void gf2n::randomize(PRNG &G)
{
  a= G.get_doubleword();
  a&= mask;
}

void gf2n::output(ostream &s, bool human) const
{
  if (human)
    {
      s << *this;
    }
  else
    {
      s.write((char *) &a, sizeof(__m128i));
    }
}

void gf2n::input(istream &s, bool human)
{
  if (human)
    {
      s >> *this;
    }
  else
    {
      s.read((char *) &a, sizeof(__m128i));
    }
}
