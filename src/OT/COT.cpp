/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include "COT.h"
#include "LSSS/PRSS.h"
#include "Tools/Fault.h"
#include "config.h"

using namespace std::chrono;

void Sender_COT::init(Player &P, int i, CryptoPP::RandomPool &RNG, unsigned int connectionNb)
{
  pair= i;
  connection= connectionNb;
  ROT_S.resize(OT_comp_sec);
  string input, output;

  // Only generate one public key
  ROT_S[0].init(output, RNG);
  P.send_to_player(i, output, connectionNb);

  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      if (j != 0)
        {
          ROT_S[j]= ROT_S[0];
          ROT_S[j].reset();
        }
      P.receive_from_player(i, input, connectionNb);
      ROT_S[j].message(input, j);
    }
}

void Receiver_COT::init(Player &P, int i, CryptoPP::RandomPool &RNG, vector<int> choicebits, unsigned int connectionNb)
{
  pair= i;
  connection= connectionNb;

  ROT_R.resize(OT_comp_sec);
  string input, output;

  // We only have one public key coming to us
  P.receive_from_player(i, input, connection);

  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      ROT_R[j].init(input, choicebits[j]);
      ROT_R[j].message(output, j, RNG);
      P.send_to_player(i, output, connection);
    }
  compute_Delta();
}

string Sender_COT::get_seeds() const
{
  string seeds;
  for (const SimpleOT_Sender &S : ROT_S)
    {
      seeds+= S.get_seeds();
    }
  return seeds;
}

string Receiver_COT::get_seeds() const
{
  string seeds;
  for (const SimpleOT_Receiver &R : ROT_R)
    {
      seeds+= R.get_seed();
    }
  return seeds;
}

void Sender_COT::start_run(int i, const string &seeds, const string &nonce, unsigned int connectionNb)
{
  pair= i;
  connection= connectionNb;
  ROT_S.resize(OT_comp_sec);
  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      ROT_S[j].start_run(seeds.substr(j * 2 * SEED_SIZE, 2 * SEED_SIZE), nonce);
    }
}

void Receiver_COT::start_run(int i, const string &seeds, const string &nonce, const vector<int> &choicebits, unsigned int connectionNb)
{
  pair= i;
  connection= connectionNb;
  ROT_R.resize(OT_comp_sec);
  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      ROT_R[j].start_run(seeds.substr(j * SEED_SIZE, SEED_SIZE), nonce, choicebits.at(j));
    }
  compute_Delta();
}

void Sender_COT::next_iteration(Player &P,
                                unsigned int sz_aB, vector<aBit> &aB,
                                const BitVector &x)
{
  // Step 1 and 2
  vector<BitMatrix> ttM(2, BitMatrix(sz_aB));
  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      for (unsigned int i= 0; i < 2; i++)
        {
          ROT_S[j].get_random_bits(i, j, ttM[i]);
        }
    }

  // Duplicate x to each row of xMatrix
  BitMatrix xMatrix(sz_aB);
  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      xMatrix.set_row_up_to(j, x);
    }

  // Test only: a cheating player uses other choice bits in half of the rows, for the first OT
  if (fault("ot_inconsistent_rows", P.whoami()))
    {
      for (unsigned int j= 0; j < OT_comp_sec / 2; j++)
        {
          xMatrix.squares[0].bytes[j][0]^= 1;
        }
    }

  // Do x+tt[0]+tt[1]
  xMatrix.add(ttM[0]);
  xMatrix.add(ttM[1]);

  // Now send xMatrix to the other player
  char *buff= new char[16 * xMatrix.size()];
  xMatrix.output(buff);
  P.send_to_player(pair, (uint8_t *) buff, 16 * xMatrix.size(), connection);
  delete[] buff;

  // Step 4
  gf2n t;
  ttM[0].transpose();
  for (unsigned int i= 0; i < sz_aB; i++)
    {
      unsigned int blk= i >> 7, entry= i & 127;
      t= ttM[0].to_gf2n(entry, blk);
      aB[i].set_MAC(pair, t);
    }
}

void Receiver_COT::next_iteration(Player &P,
                                  unsigned int sz_aB, vector<aBit> &aB)
{
  // Step 1
  BitMatrix qqM(sz_aB);
  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      ROT_R[j].get_random_bits(j, qqM);
    }

  // Step 2 and 3
  BitMatrix xMatrix(sz_aB);
  unsigned int len;
  const uint8_t *P_buff= P.receive_from_player(pair, len, connection);
  // Length from a peer: input() reads 16*size() bytes
  if (len != 16 * (unsigned int) xMatrix.size())
    {
      throw OT_error();
    }
  xMatrix.input((char *) P_buff);

  // Zero row of xMatrix if b=0
  for (unsigned int j= 0; j < OT_comp_sec; j++)
    {
      int b= ROT_R[j].get_bit();
      if (b == 0)
        {
          xMatrix.zero_row(j);
        }
    }
  qqM.add(xMatrix);

  // Step 4
  gf2n q;
  qqM.transpose();
  for (unsigned int i= 0; i < sz_aB; i++)
    {
      unsigned int blk= i >> 7, entry= i & 127;
      q= qqM.to_gf2n(entry, blk);
      aB[i].set_Key(pair, q);
    }
}

// Convert the vector of length OT_comp_sec/8 into a GF(2^OT_comp_sec) element
gf2n to_gf2n(const vector<uint8_t> &xx)
{
  gf2n a;
  a.assign_zero();
  for (int i= OT_comp_sec / 8 - 1; i >= 0; i--)
    {
      a.SHL(a, 8);
      a.add(xx[i]);
    }
  return a;
}

void Receiver_COT::compute_Delta()
{
  vector<int> bits(OT_comp_sec);
  for (unsigned int i= 0; i < OT_comp_sec; i++)
    {
      bits[i]= ROT_R[i].get_bit();
    }
  Delta= Delta_from_choicebits(bits);
}

gf2n Delta_from_choicebits(const vector<int> &bits)
{
  vector<uint8_t> DeltaV(OT_comp_sec / 8);
  for (unsigned int i= 0; i < OT_comp_sec; i++)
    {
      DeltaV[i / 8]+= bits.at(i) << (i % 8);
    }
  return to_gf2n(DeltaV);
}

void Sender_COT::next_checked_iteration(Player &P,
                                        unsigned int sz_aB, vector<aBit> &aB,
                                        BitVector &x)
{
  next_iteration(P, sz_aB, aB, x);
  // Agree PRNG for checking
  vector<unsigned int> A(P.nplayers());
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      A[i]= 0;
    }
  A[P.whoami()]= 1;
  A[pair]= 1;

  uint8_t seed[SEED_SIZE];
  AgreeRandom(P, A, seed, SEED_SIZE, connection);
  PRNG G2;
  G2.SetSeedFromRandom(seed);

  // Compute the check data for the sender
  gf2n xc, chi, tc, temp;
  xc.assign_zero();
  tc.assign_zero();

  for (unsigned int j= 0; j < sz_aB; j++)
    {
      chi.randomize(G2);
      if (aB[j].get_value())
        {
          xc.add(chi);
        }
      temp.mul(chi, aB[j].get_MAC(pair));
      tc.add(temp);
    }
  // Now send xc and tc to the Receiver
  uint8_t buff[2 * sizeof(gf2n)];
  xc.output(buff);
  tc.output(buff + sizeof(gf2n));
  P.send_to_player(pair, buff, 2 * sizeof(gf2n), connection);
}

void Receiver_COT::next_checked_iteration(Player &P,
                                          unsigned int sz_aB, vector<aBit> &aB)
{
  next_iteration(P, sz_aB, aB);
  // Agree PRNG for checking
  vector<unsigned int> A(P.nplayers());
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      A[i]= 0;
    }
  A[P.whoami()]= 1;
  A[pair]= 1;

  uint8_t seed[SEED_SIZE];
  AgreeRandom(P, A, seed, SEED_SIZE, connection);
  PRNG G2;
  G2.SetSeedFromRandom(seed);

  // Compute the check data for the receiver
  gf2n xc, tc, qc, chi, temp;
  qc.assign_zero();

  for (unsigned int j= 0; j < sz_aB; j++)
    {
      chi.randomize(G2);
      temp.mul(chi, aB[j].get_Key(pair));
      qc.add(temp);
    }

  // Get xc and tc from the Sender
  unsigned int len;
  const uint8_t *P_buff= P.receive_from_player(pair, len, connection);
  if (len != 2 * sizeof(gf2n))
    {
      throw OT_error();
    }
  xc.input(P_buff);
  tc.input(P_buff + sizeof(gf2n));

  // Do the check
  gf2n eq;
  eq.mul(xc, Delta);
  eq.add(tc);
  eq.add(qc);
  if (!eq.is_zero())
    {
      throw bad_value();
    }
}
