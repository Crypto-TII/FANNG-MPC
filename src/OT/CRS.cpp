/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include "CRS.h"

#include <cstring>
#include <openssl/bn.h>
#include <openssl/err.h>
#include <openssl/obj_mac.h>
#include <stdexcept>

// Only read after it is made, so all threads use the same one
static const EC_GROUP *curve()
{
  static const EC_GROUP *group= EC_GROUP_new_by_curve_name(NID_X9_62_prime256v1);
  if (group == NULL)
    {
      throw runtime_error("OpenSSL has no curve P-256");
    }
  return group;
}

static void check(int ok)
{
  if (ok != 1)
    {
      throw runtime_error("an operation on the elliptic curve failed");
    }
}

static shared_ptr<EC_POINT> new_point()
{
  shared_ptr<EC_POINT> P(EC_POINT_new(curve()), EC_POINT_clear_free);
  check(P != nullptr);
  return P;
}

CRS::Scalar CRS::Random_Scalar() const
{
  shared_ptr<BIGNUM> x(BN_secure_new(), BN_clear_free);
  check(x != nullptr);
  do
    {
      check(BN_priv_rand_range(x.get(), EC_GROUP_get0_order(curve())));
    }
  while (BN_is_zero(x.get()));
  return x;
}

CRS::Point CRS::Multiply_Generator(const Scalar &x) const
{
  shared_ptr<EC_POINT> R= new_point();
  check(EC_POINT_mul(curve(), R.get(), x.get(), NULL, NULL, NULL));
  return R;
}

CRS::Point CRS::Multiply(const Scalar &x, const Point &P) const
{
  shared_ptr<EC_POINT> R= new_point();
  check(EC_POINT_mul(curve(), R.get(), NULL, P.get(), x.get(), NULL));
  return R;
}

CRS::Point CRS::Add(const Point &P, const Point &Q) const
{
  shared_ptr<EC_POINT> R= new_point();
  check(EC_POINT_add(curve(), R.get(), P.get(), Q.get(), NULL));
  return R;
}

CRS::Point CRS::Subtract(const Point &P, const Point &Q) const
{
  shared_ptr<EC_POINT> R= new_point();
  check(EC_POINT_copy(R.get(), Q.get()));
  check(EC_POINT_invert(curve(), R.get(), NULL));
  check(EC_POINT_add(curve(), R.get(), P.get(), R.get(), NULL));
  return R;
}

void CRS::EncodePoint(unsigned char *encodedPoint, const Point &P) const
{
  memset(encodedPoint, 0, EncodedPointSize());
  if (!EC_POINT_is_at_infinity(curve(), P.get()))
    {
      check(EC_POINT_point2oct(curve(), P.get(), POINT_CONVERSION_COMPRESSED, encodedPoint, EncodedPointSize(), NULL) == EncodedPointSize());
    }
}

CRS::Point CRS::DecodePoint(const string &encodedPoint) const
{
  shared_ptr<EC_POINT> P= new_point();
  if (encodedPoint.size() != EncodedPointSize() ||
      EC_POINT_oct2point(curve(), P.get(), (const unsigned char *) encodedPoint.data(), encodedPoint.size(), NULL) != 1 ||
      EC_POINT_is_at_infinity(curve(), P.get()))
    {
      ERR_clear_error(); // the TLS connections of this thread must not see it
      throw OT_error();
    }
  return P;
}
