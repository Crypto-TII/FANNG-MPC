/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/
#include "SimpleROT.h"
#include "Tools/Crypto.h"

void SimpleOT_Sender::init(string &output, CryptoPP::RandomPool &RNG)
{
  complete= false;

  // Sender Inputs
  y.Randomize(RNG, crs.FieldSize().BitCount());
  S= crs.Multiply(y, crs.Get_G(0));
  T= crs.Multiply(y, S);

  //cout << "i:" <<  y << endl << S.x << endl << T.x << endl;

  PRG.resize(2);

  int len= crs.EncodedPointSize();
  vector<unsigned char> data(len);
  crs.EncodePoint(data.data(), S);
  output.assign((char *) data.data(), len);
}

void SimpleOT_Receiver::init(const string &input, int choicebit)
{
  complete= false;

  // Choice bit
  b= choicebit;

  int len= crs.EncodedPointSize();
  if (input.size() != (size_t) len)
    {
      throw OT_error();
    }
  const unsigned char *data= (const unsigned char *) input.c_str();
  crs.DecodePoint(S, data, len);

  // Abort if the public key is invalid
  if (S.identity == true)
    {
      throw OT_error();
    }
}

void SimpleOT_Receiver::message(string &output, unsigned int domain,
                                CryptoPP::RandomPool &RNG)
{
  if (complete)
    {
      return;
    }

  CryptoPP::Integer x;
  CryptoPP::ECPPoint R, V;
  x.Randomize(RNG, crs.FieldSize().BitCount());
  R= crs.Multiply(x, crs.Get_G(0));
  if (b == 1)
    {
      R= crs.Add(R, S);
    }

  int len= crs.EncodedPointSize();
  vector<unsigned char> data(3 * len + 4);
  crs.EncodePoint(data.data(), R);
  output.assign((char *) data.data(), len);

  complete= true;

  V= crs.Multiply(x, S);
  crs.EncodePoint(data.data(), S);
  crs.EncodePoint(data.data() + len, R);
  crs.EncodePoint(data.data() + 2 * len, V);
  INT_TO_BYTES(data.data() + 3 * len, domain);
  PRG.SetSeed(data.data(), 3 * len + 4);
}

void SimpleOT_Sender::message(const string &input, unsigned int domain)
{
  if (complete)
    {
      return;
    }
  //cout << "m:" << y << endl << S.x << endl << T.x << endl;

  CryptoPP::ECPPoint R, V0, V1, Tm;
  int len= crs.EncodedPointSize();
  if (input.size() != (size_t) len)
    {
      throw OT_error();
    }
  const unsigned char *odata= (const unsigned char *) input.c_str();
  crs.DecodePoint(R, odata, len);

  // Abort if the public key is invalid
  if (R.identity == true)
    {
      throw OT_error();
    }

  complete= true;
  V0= crs.Multiply(y, R);
  Tm= crs.Inverse(T);
  V1= crs.Add(V0, Tm);

  vector<unsigned char> data(3 * len + 4);
  INT_TO_BYTES(data.data() + 3 * len, domain);
  crs.EncodePoint(data.data(), S);
  crs.EncodePoint(data.data() + len, R);
  crs.EncodePoint(data.data() + 2 * len, V0);
  PRG[0].SetSeed(data.data(), 3 * len + 4);

  crs.EncodePoint(data.data(), S);
  crs.EncodePoint(data.data() + len, R);
  crs.EncodePoint(data.data() + 2 * len, V1);
  PRG[1].SetSeed(data.data(), 3 * len + 4);
}

static string seed_of(const PRNG &G)
{
  return string((const char *) G.get_seed(), SEED_SIZE);
}

static void seed_for_run(PRNG &G, const string &seed, const string &nonce)
{
  string s= Hash("FANNG-MPC base OT" + seed + nonce);
  G.SetSeedFromRandom((uint8_t *) &s[0]);
}

string SimpleOT_Sender::get_seeds() const
{
  return seed_of(PRG[0]) + seed_of(PRG[1]);
}

void SimpleOT_Sender::start_run(const string &seeds, const string &nonce)
{
  PRG.resize(2);
  for (unsigned int i= 0; i < 2; i++)
    {
      seed_for_run(PRG[i], seeds.substr(i * SEED_SIZE, SEED_SIZE), nonce);
    }
  complete= true;
}

string SimpleOT_Receiver::get_seed() const
{
  return seed_of(PRG);
}

void SimpleOT_Receiver::start_run(const string &seed, const string &nonce, int choicebit)
{
  b= choicebit;
  seed_for_run(PRG, seed, nonce);
  complete= true;
}

void SimpleOT_Sender::get_random_bits(unsigned int i, unsigned int row, BitMatrix &M)
{
  if (!complete)
    {
      throw OT_error();
    }
  M.randomize(row, PRG[i]);
}

void SimpleOT_Receiver::get_random_bits(unsigned int row, BitMatrix &M)
{
  if (!complete)
    {
      throw OT_error();
    }
  M.randomize(row, PRG);
}

void SimpleOT_Sender::get_random_bits(unsigned int i, gfp &a)
{
  if (!complete)
    {
      throw OT_error();
    }
  a.randomize(PRG[i]);
}

void SimpleOT_Receiver::get_random_bits(gfp &a)
{
  if (!complete)
    {
      throw OT_error();
    }
  a.randomize(PRG);
}

void SimpleOT_Sender::get_random_bits(unsigned int i, BitVector &v)
{
  if (!complete)
    {
      throw OT_error();
    }
  v.randomize(PRG[i]);
}

void SimpleOT_Receiver::get_random_bits(BitVector &v)
{
  if (!complete)
    {
      throw OT_error();
    }
  v.randomize(PRG);
}
