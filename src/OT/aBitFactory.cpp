/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include <iterator>
#include "aBitFactory.h"
#include "cryptopp/osrng.h"

#include "COT.h"
#include "LSSS/PRSS.h"
#include "Offline/Material_Run.h"
#include "Tools/Crypto.h"
#include "Tools/Fault.h"
#include "Tools/Timer.h"
#include "Tools/parse.h"
#include "config.h"


#define min_l 16384
#define max_l 131072

/* The random OTs with every other player. Returns their seeds: for each player those of the OTs in which we
 * are the sender, then those in which we are the receiver. The part of whoami is empty
 */
string aBitFactory::base_OTs(Player &P, const vector<int> &choicebits)
{
  unsigned int n= P.nplayers(), whoami= P.whoami();

  // Seeded from the OS; a plain RandomPool is seeded only from the clock
  CryptoPP::AutoSeededRandomPool RNG;

  /* We do first the Random OTs between i and whoami where
   * the sender is the value which is smallest
   */
  for (unsigned int i= 0; i < n; i++)
    {
      if (i < whoami)
        { // In this case i is the sender
          COTR[i].init(P, i, RNG, choicebits);
        }
      else if (i > whoami)
        { // In this case whoami is the sender
          COTS[i].init(P, i, RNG);
        }
    }

  /* Now do it the other way around */
  for (unsigned int i= 0; i < n; i++)
    {
      if (i > whoami)
        { // In this case i is the receiver
          COTR[i].init(P, i, RNG, choicebits);
        }
      else if (i < whoami)
        { // In this case whoami is the receiver
          COTS[i].init(P, i, RNG);
        }
    }

  string seeds;
  for (unsigned int i= 0; i < n; i++)
    {
      if (i != whoami)
        {
          seeds+= COTS[i].get_seeds() + COTR[i].get_seeds();
        }
    }
  return seeds;
}

void aBitFactory::Initialize(Player &P)
{
  gf2n::init_field(OT_comp_sec);

  unsigned int n= P.nplayers(), whoami= P.whoami();
  G.ReSeed(20000);

  // Made, if needed, when the run started
  vector<int> choicebits= Choicebits::read_from_config_file(whoami)->to_vector();

  COTS.resize(n);
  COTR.resize(n);

  // Only the first run with these choice bits does base OTs. Later runs use the seeds kept then, so no player can
  // change its key Delta between two runs
  const unsigned int part= Sender_COT::seeds_size + Receiver_COT::seeds_size;
  string seeds= material_run.keys.base_OT_seeds();
  uint8_t random[SEED_SIZE];
  if (seeds.empty())
    {
      seeds= base_OTs(P, choicebits);
      AgreeRandom(P, random, SEED_SIZE, 2);
      material_run.keys.save_base_OTs(string((char *) random, SEED_SIZE), seeds);
    }
  check_length(seeds.size(), (n - 1) * part);

  // Every run gets its own PRGs: each player adds to this nonce
  AgreeRandom(P, random, SEED_SIZE, 2);
  const string nonce((char *) random, SEED_SIZE);
  unsigned long at= 0;
  for (unsigned int i= 0; i < n; i++)
    {
      if (i != whoami)
        {
          COTS[i].start_run(i, seeds.substr(at, Sender_COT::seeds_size), nonce);
          COTR[i].start_run(i, seeds.substr(at + Sender_COT::seeds_size, Receiver_COT::seeds_size), nonce, choicebits);
          at+= part;
        }
    }

  int i0= 0;
  if (whoami == 0)
    {
      i0= 1;
    }
  Delta= COTR[i0].get_Delta();
  aBit::set_nplayers(n, whoami, Delta);

  // This is the max size here
  aBits.resize(8 * max_l + OT_comp_sec);
  xvec.resize(8 * max_l + OT_comp_sec);

  default_l= 8;

  printf("Finished Base-OTs\n");
}

/* Algorithm 16 Steps 1-4 of ePrint 2017/214 */
unsigned int aBitFactory::make_aBits(unsigned int l, Player &P)
{
  unsigned int m= 8 * l, ldash= l + OT_comp_sec / 8;

  unsigned int n= P.nplayers(), whoami= P.whoami();

  /* Step 1 */
  unsigned int sz_aBits= m + OT_comp_sec;
  xvec.randomize_at(0, ldash, G);
  for (unsigned int i= 0; i < sz_aBits; i++)
    {
      aBits[i].set_value(xvec.get_bit(i));
    }

  /* Step 2 */
  vector<vector<gf2n>> M(n);
  vector<vector<gf2n>> K(n);

  for (unsigned int i= 0; i < n; i++)
    {
      if (i < whoami)
        {
          COTS[i].next_checked_iteration(P, sz_aBits, aBits, xvec);
        }
      else if (i > whoami)
        {
          COTR[i].next_checked_iteration(P, sz_aBits, aBits);
        }
    }
  for (unsigned int i= 0; i < n; i++)
    {
      if (i > whoami)
        {
          COTS[i].next_checked_iteration(P, sz_aBits, aBits, xvec);
        }
      else if (i < whoami)
        {
          COTR[i].next_checked_iteration(P, sz_aBits, aBits);
        }
    }

  /* Step 4 */

  /* Step 4a and 4b */
  uint8_t seed[SEED_SIZE];
  AgreeRandom(P, seed, SEED_SIZE, 2);
  PRNG G2;
  G2.SetSeedFromRandom(seed);
  gf2n chi;
  aBit C, T;
  for (unsigned int i= 0; i < m; i++)
    {
      chi.randomize(G2);
      T.mult_by(chi, aBits[i]);
      C.add(T);
    }
  for (unsigned int h= 0; h < OT_comp_sec; h++)
    {
      chi.assign_zero();
      chi.set_bit(h, 1);
      T.mult_by(chi, aBits[m + h]);
      C.add(T);
    }

  /* Step 4d */
  vector<gf2n> CC(n);
  CC[0]= C.get_raw_value();
  for (unsigned int i= 1; i < n; i++)
    {
      CC[i].randomize(G);
      CC[0].sub(CC[i]);
    }
  // Now send CC[i] to player i and get the corresponding
  // value back
  vector<string> o(n, string(gf2n::size(), ' '));
  for (unsigned int i= 0; i < n; i++)
    {
      if (i != P.whoami())
        {
          CC[i].output(o[i], 0);
        }
    }
  tamper(o, "abit_check_share", P.whoami());
  P.Send_Distinct_And_Receive(o, 2);
  for (unsigned int i= 0; i < n; i++)
    {
      if (i != P.whoami())
        {
          check_length(o[i].size(), gf2n::size());
          CC[i].input(o[i], 0);
          CC[P.whoami()].add(CC[i]);
        }
    }
  // CC[P.whoami()] now holds the new local share of the value in C

  /* Step 4e */
  CC[P.whoami()].output(o[P.whoami()], 0);
  tamper(o[P.whoami()], "abit_check_sum", P.whoami());
  P.Broadcast_Receive(o, true, 2);
  for (unsigned int i= 0; i < n; i++)
    {
      if (i != P.whoami())
        {
          check_length(o[i].size(), gf2n::size());
          CC[i].input(o[i], 0);
          CC[P.whoami()].add(CC[i]);
        }
    }
  // CC[P.whoami()] now holds the reconstructed value of the shared value C

  /* Step 4f */
  // Compute Z_i^i
  gf2n Zi;
  Zi.add(CC[P.whoami()], C.get_raw_value());
  Zi.mul(Delta);
  for (unsigned int i= 0; i < n; i++)
    {
      if (i != P.whoami())
        {
          Zi.add(C.get_Key(i));
        }
    }
  vector<vector<gf2n>> data(n + 2, vector<gf2n>(n));
  data[0][P.whoami()]= C.get_raw_value();
  for (unsigned int i= 0; i < n; i++)
    {
      if (i != P.whoami())
        {
          data[i + 1][P.whoami()]= C.get_MAC(i);
        }
      else
        {
          data[i + 1][P.whoami()]= Zi;
        }
    }
  Commit_And_Open(data, P, true, 2);

  /* Step 4g */
  // Check sum z_j^i
  gf2n zz;
  zz.assign_zero();
  for (unsigned int j= 0; j < n; j++)
    {
      zz.add(data[P.whoami() + 1][j]);
    }
  if (!zz.is_zero())
    {
      throw OT_error();
    }

  // Check the equation
  for (unsigned int j= 0; j < n; j++)
    {
      if (j != P.whoami())
        {
          zz.mul(data[0][j], Delta);
          zz.add(C.get_Key(j));
          zz.add(data[P.whoami() + 1][j]);
          if (!zz.is_zero())
            {
              throw OT_error();
            }
        }
    }

  // Do check of broadcasts
  P.Check_Broadcast(2);

  // We want to save m of these aBits for later
  return m;
}

void aBitFactory::tune(Player &P, list<aBit> &aBl, int verbose)
{
  unsigned int l= min_l; // Pick a large value here as sometimes have noisy results
  Timer T;
  if (verbose > 0)
    {
      cout << "Tuning aBitFactory\n";
    }
  list<aBit>::iterator it;
  double mx= 0;
  while (l <= max_l)
    {
      unsigned int sz= 0;
      T.reset();
      while (sz < 10 * l)
        {
          T.start();
          unsigned int m= make_aBits(l, P);
          T.stop();
          sz+= m;
          copy(aBits.begin(), aBits.begin() + m, back_inserter(aBl));
        }
      double e= sz / T.elapsed();
      if (verbose > 0)
        {
          cout << l << "\t" << e << "  " << sz << endl;
        }
      if (e > mx)
        {
          mx= e;
          default_l= l;
        }
      l= 2 * l;
    }
  /* Player 0 now needs to tell the other players what number to take */
  if (P.whoami() == 0)
    {
      string ss= to_string(default_l);
      tamper(ss, "abit_batch", 0, '9');
      P.send_all(ss, 2);
    }
  else
    {
      string ss;
      P.receive_from_player(0, ss, 2);
      istringstream is(ss);
      is >> default_l;
      // Player 0 can only have chosen one of the sizes tried above; aBits has room for max_l
      if (default_l < min_l || default_l > max_l || (default_l & (default_l - 1)) != 0)
        {
          throw bad_value();
        }
    }
  if (verbose > 0)
    {
      cout << "New default_l = " << default_l << endl;
    }
}
