/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#ifndef _CRS
#define _CRS

/* The elliptic curve of the base OTs: P-256, with the code of OpenSSL. Its
 * multiplication takes the same time for every scalar
 */

#include "Exceptions/Exceptions.h"

#include <memory>
#include <openssl/ec.h>
using namespace std;

class CRS
{
public:
  // Neither changes after it is made, so copies can share it
  typedef shared_ptr<const EC_POINT> Point;
  typedef shared_ptr<const BIGNUM> Scalar;

  // Uniform, from 1 to the order of the curve minus 1
  Scalar Random_Scalar() const;

  Point Multiply_Generator(const Scalar &x) const;
  Point Multiply(const Scalar &x, const Point &P) const;
  Point Add(const Point &P, const Point &Q) const;
  Point Subtract(const Point &P, const Point &Q) const;

  // Compressed points
  unsigned int EncodedPointSize() const
  {
    return 33;
  }
  // The point at infinity gives zeros
  void EncodePoint(unsigned char *encodedPoint, const Point &P) const;
  // Throws if this is not a point on the curve, or the point at infinity
  Point DecodePoint(const string &encodedPoint) const;
};

#endif
