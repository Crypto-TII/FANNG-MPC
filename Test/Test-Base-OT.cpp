/*
Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#define CATCH_CONFIG_MAIN

#include "Exceptions/Exceptions.h"
#include "OT/SimpleROT.h"
#include <catch2/catch.hpp>

using namespace std;

static string encode(const CRS &crs, const CRS::Point &P)
{
  string s(crs.EncodedPointSize(), 1);
  crs.EncodePoint((unsigned char *) &s[0], P);
  return s;
}

static string from_hex(const string &hex)
{
  string s;
  for (size_t i= 0; i < hex.size(); i+= 2)
    {
      s+= (char) stoi(hex.substr(i, 2), nullptr, 16);
    }
  return s;
}

// The generator of P-256 (FIPS 186), compressed: y is odd
static const string generator= from_hex("036b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296");

TEST_CASE("the curve is P-256, and its operations fit together")
{
  CRS crs;
  CRS::Point G= crs.DecodePoint(generator);
  REQUIRE(encode(crs, G) == generator);
  CRS::Scalar x= crs.Random_Scalar(), y= crs.Random_Scalar();
  CRS::Point X= crs.Multiply_Generator(x), Y= crs.Multiply_Generator(y);
  CHECK(encode(crs, X) != encode(crs, Y));
  CHECK(encode(crs, crs.Multiply(x, G)) == encode(crs, X));
  CHECK(encode(crs, crs.Multiply(x, Y)) == encode(crs, crs.Multiply(y, X)));
  CHECK(encode(crs, crs.Subtract(crs.Add(X, Y), Y)) == encode(crs, X));
  CHECK(encode(crs, crs.Subtract(X, X)) == string(33, 0)); // the point at infinity
}

TEST_CASE("a point from another player must be a compressed point on the curve")
{
  CRS crs;
  string wrong_x= generator;
  int refused= 0;
  for (int i= 0; i < 64; i++) // about half of all x have no point
    {
      wrong_x[32]= (char) i;
      try
        {
          crs.DecodePoint(wrong_x);
        }
      catch (OT_error &)
        {
          refused++;
        }
    }
  CHECK(refused > 10);
  CHECK(refused < 54);

  string uncompressed= generator, large_x= generator;
  uncompressed[0]= 4;
  for (int i= 1; i < 33; i++)
    {
      large_x[i]= (char) 0xFF; // not below the prime
    }
  for (const string &bad : {string(), string(1, 0), string(33, 0), generator.substr(0, 32), generator + 'x', uncompressed, large_x})
    {
      CHECK_THROWS_AS(crs.DecodePoint(bad), OT_error);
    }
}

TEST_CASE("the receiver gets the message of its choice bit, and only that one")
{
  for (int b= 0; b < 2; b++)
    {
      SimpleOT_Sender S;
      SimpleOT_Receiver R;
      string key, answer;
      S.init(key);
      R.init(key, b);
      R.message(answer, 7);
      S.message(answer, 7);
      BitVector m[2], r;
      for (BitVector *v : {&m[0], &m[1], &r})
        {
          v->resize(256);
        }
      S.get_random_bits(0, m[0]);
      S.get_random_bits(1, m[1]);
      R.get_random_bits(r);
      CHECK(r.equals(m[b]));
      CHECK(!r.equals(m[1 - b]));
    }
}
