/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include <iomanip>
#include <algorithm>
#include <iostream>
using namespace std;

#include "Math/Matrix.h"
#include "Open_Protocol.h"
#include "Tools/Crypto.h"
#include "Tools/Fault.h"

Open_Protocol::Open_Protocol()
{
  vals.resize(maximum_number_of_ssl_connections);
  macs.resize(maximum_number_of_ssl_connections);
  sha256.resize(maximum_number_of_ssl_connections);
  for (unsigned int i= 0; i < maximum_number_of_ssl_connections; i++)
    {
      macs[i].resize(Share::SD.nmacs);
      SHA256_Init(&sha256[i]);
      // Counts the balance of sends and receives in each connection
      counter[i]= 0;
      // Counts the balance of all opens in each connection
      open_cnt[i]= 0;
    }
}

Open_Protocol::~Open_Protocol()
{
  for (unsigned int i= 0; i < number_of_used_connections; i++)
    {
      if (open_cnt[i] > 0)
        {
          cerr << "Problem cleaning up Open_Protocol object. Data is still hanging around" << endl;
          abort();
        }
    }
}

void Open_Protocol::AddToMacs(const vector<Share> &shares, int connection)
{
  for (unsigned int i= 0; i < shares.size(); i++)
    {
      for (unsigned int j= 0; j < Share::SD.nmacs; j++)
        {
          macs[connection][j].push_back(shares[i].mac[j]);
        }
    }
}

void Open_Protocol::AddToValues(const vector<gfp> &values, int connection)
{
  vals[connection].insert(vals[connection].end(), values.begin(), values.end());
}

// Negative tests (Tools/Fault.h): a last byte that is missing, and a field value that is not below p
static void inject_faults(uint8_t *message, size_t &length, unsigned int whoami)
{
  if (length > 0 && fault("short_message", whoami))
    {
      length--;
    }
  if (length > 0 && fault("value_out_of_range", whoami))
    {
      memset(message, 0xFF, gfp::size());
    }
}

void Open_Protocol::Open_To_All_Begin(vector<gfp> &values,
                                      const vector<Share> &S, Player &P,
                                      int connection,
                                      bool verbose)
{
  values.resize(S.size()); // Get rid of tiresome segfault errors
  unsigned long max_len= S.size() * gfp::size() * Share::SD.M.row_dim();

  buff.resize(max_len);

  if (verbose)
    {
      cout << "Size: " << S.size() << " " << S[0].a.size() << endl;
    }
  if (Share::SD.type == Full)
    {
      size_t length= 0;
      for (unsigned int i= 0; i < S.size(); i++)
        {
          values[i]= S[i].a[0];
#ifdef FANNG_FAULT_INJECTION
          // The first value that is opened alone becomes 1 larger for all players
          static bool added= false;
          if (!added && S.size() == 1 && connection == 0 && fault("add_to_opening", P.whoami()))
            {
              added= true;
              values[i].add(gfp(1));
            }
#endif
          length+= values[i].output(buff.get_buffer() + length);
        }
      inject_faults(buff.get_buffer(), length, P.whoami());
      P.send_all(buff.get_buffer(), length, connection);
    }
  else
    {
      for (unsigned int p= 0; p < P.nplayers(); p++)
        {
          if (Share::SD.OpenC[P.whoami()][p] == 1 && p != P.whoami())
            {
              size_t length= 0;
              for (unsigned int k= 0; k < S[0].a.size(); k++)
                {
                  for (unsigned int i= 0; i < S.size(); i++)
                    {
                      if (Share::SD.RCt[P.whoami()][p][k] == 1)
                        {
                          length+= S[i].a[k].output(buff.get_buffer() + length);
                        }
                    }
                }
              inject_faults(buff.get_buffer(), length, P.whoami());
              P.send_to_player(p, buff.get_buffer(), length, connection);
            }
        }
    }
  counter[connection]+= S.size();
}

/* All data for the checkig is processed here to ensure 
 * we get no inconsistency in check when swapping between
 * connection zero and connection one
 */
void Open_Protocol::Open_To_All_End(vector<gfp> &values, const vector<Share> &S,
                                    Player &P, int connection, bool verbose)
{
  /* No need to resize buff, as Open_To_All_Begin did that */

  if (verbose)
    {
      cout << "Size: " << S.size() << " " << S[0].a.size() << endl;
    }

  const uint8_t *P_sbuff= 0;
  unsigned int length, p= P.whoami();
  if (Share::SD.type == Full)
    {
      gfp a;
      for (unsigned int j= 0; j < P.nplayers(); j++)
        {
          if (j != p)
            {
              P_sbuff= P.receive_from_player(j, length, connection);
              // The length comes from a peer: check it before parsing
              if (length != S.size() * gfp::size())
                {
                  throw invalid_length();
                }
              length= 0;
              for (unsigned int i= 0; i < S.size(); i++)
                {
                  length+= a.input(P_sbuff + length);
                  values[i].add(a);
                }
            }
        }
      AddToMacs(S, connection);
      AddToValues(values, connection);
    }
  else
    {
      vector<vector<gfp>> vs(Share::SD.ReconS[p].size(), vector<gfp>(S.size()));
      int c= 0;
      for (unsigned int j= 0; j < P.nplayers(); j++)
        {
          if (Share::SD.OpenC[j][p] == 1 && j != p)
            {
              P_sbuff= P.receive_from_player(j, length, connection);
              unsigned int n_sent= 0;
              for (unsigned int k= 0; k < Share::SD.M.shares_per_player(j); k++)
                {
                  n_sent+= Share::SD.RCt[j][p][k];
                }
              // The length comes from a peer: check it before parsing
              if (length != n_sent * S.size() * gfp::size())
                {
                  throw invalid_length();
                }
            }

          length= 0;
          for (unsigned int k= 0; k < Share::SD.M.shares_per_player(j); k++)
            {
              if (j == p)
                {
                  for (unsigned int i= 0; i < S.size(); i++)
                    {
                      vs[c][i]= S[i].a[k];
                    }
                  c++;
                }
              else if (Share::SD.RCt[j][p][k] == 1)
                {
                  for (unsigned int i= 0; i < S.size(); i++)
                    {
                      length+= vs[c][i].input(P_sbuff + length);
                    }
                  c++;
                }
            }
        }

      dot_product(values, Share::SD.ReconS[p], vs);
      vector<vector<gfp>> ssv(Share::SD.ReconSS[p].size(), vector<gfp>(vs[0].size()));
      Mul(ssv, Share::SD.ReconSS[p], vs);

      // Prepare to hash into the state
      size_t hash_len= 0;
      for (unsigned int i= 0; i < S.size(); i++)
        {
          for (unsigned int j= 0; j < ssv.size(); j++)
            {
              hash_len+= ssv[j][i].output(buff.get_buffer() + hash_len);
            }
        }
      // Hash into the state
      SHA256_Update(&sha256[connection], buff.get_buffer(), hash_len);
    }

  counter[connection]-= S.size();
  open_cnt[connection]+= values.size();
  if (open_cnt[connection] > open_check_gap && counter[connection] == 0)
    {
      RunOpenCheck(P, "", connection);
    }

  //this part is done to work with the batched version of PO_Open_Stop
  const int number_of_original_connections = 3;
  if (connection >= number_of_original_connections)
    {
      RunOpenCheck(P, "", connection);
    }
}

/* We run it on the connection c as other connection might have
 * some opening still to do
 */
void Open_Protocol::RunOpenCheck(Player &P, const string &aux, int connection, bool verbose, int channel)
{
  if (channel < 0)
    {
      channel= connection;
    }
  if (Share::SD.type == Full)
    {
      uint8_t seed[SEED_SIZE];
      Create_Random_Seed(seed, SEED_SIZE, P, channel);
      PRNG G;
      G.SetSeedFromRandom(seed);

      int neqs= Share::SD.nmacs;
      vector<vector<gfp>> tau(neqs, vector<gfp>(P.nplayers()));

      vector<gfp> gami(neqs), a(neqs);

      gfp r, temp;
#ifdef FANNG_FAULT_INJECTION
      vector<gfp> last(neqs);
#endif
      for (int j= 0; j < neqs; j++)
        {
          a[j].assign_zero();
          gami[j].assign_zero();
          for (int i= 0; i < open_cnt[connection]; i++)
            {
              r.randomize(G);
              temp.mul(r, vals[connection][i]);
              a[j].add(temp);

              temp.mul(r, macs[connection][j][i]);
              gami[j].add(temp);
            }
          macs[connection][j].erase(macs[connection][j].begin(), macs[connection][j].begin() + open_cnt[connection]);
          temp.mul(a[j], P.get_mac_key(j));
          tau[j][P.whoami()].sub(gami[j], temp);
          if (fault("wrong_mac_check", P.whoami()))
            {
              tau[j][P.whoami()].add(gfp(1));
            }
#ifdef FANNG_FAULT_INJECTION
          last[j]= r;
          // The check is right only if the one opened value has a MAC that is off by this number
          if (open_cnt[connection] == 1 && fault("guess_mac_error", P.whoami()))
            {
              gfp guess(atoi(getenv("FANNG_GUESS")));
              guess.mul(r);
              tau[j][P.whoami()].add(guess);
            }
#endif
        }
      vals[connection].erase(vals[connection].begin(), vals[connection].begin() + open_cnt[connection]);

      Commit_And_Open(tau, P, false, channel);

      gfp t;
      for (int j= 0; j < neqs; j++)
        {
          t.assign_zero();
          for (unsigned int i= 0; i < P.nplayers(); i++)
            {
              t.add(tau[j][i]);
            }
          if (!t.is_zero())
            {
#ifdef FANNG_FAULT_INJECTION
              // What a player that added 1 to its MAC key can read from a failed check of one value
              if (open_cnt[connection] == 1 && fault("show_mac_error", P.whoami()))
                {
                  last[j].invert();
                  last[j].negate();
                  t.mul(last[j]);
                  cerr << "shown by the MAC check: " << t << endl;
                }
#endif
              throw mac_fail();
            }
        }

      // Now check everyone is OK, in case I am honest and another honest
      // player aborted
      //   - Removes need for the Broadcast check in original SPDZ
      vector<string> OK(P.nplayers());
      OK[P.whoami()]= "Y";
      P.Broadcast_Receive(OK, false, channel);
      for (unsigned int i= 0; i < P.nplayers(); i++)
        {
          if (OK[i].compare("Y") != 0)
            {
              throw mac_fail();
            }
        }
    }
  else
    {
      unsigned char hash[SHA256_DIGEST_LENGTH];
      SHA256_Final(hash, &sha256[connection]);
      string ss((char *) hash, SHA256_DIGEST_LENGTH);
      if (verbose)
        {
          printf("Open Check: Sending  : %d : ", P.whoami());
          for (unsigned int k= 0; k < SHA256_DIGEST_LENGTH; k++)
            {
              printf("%02x", (uint8_t) ss.c_str()[k]);
            }
          printf("\n");
          printf("%lu %d\n", ss.size(), SHA256_DIGEST_LENGTH);
        }
      P.send_all(ss, channel);
      for (unsigned int i= 0; i < P.nplayers(); i++)
        {
          if (i != P.whoami())
            {
              string is;
              P.receive_from_player(i, is, channel);
              if (verbose)
                {
                  printf("Open Check: Received : %d : ", i);
                  for (unsigned int k= 0; k < SHA256_DIGEST_LENGTH; k++)
                    {
                      printf("%02x", (uint8_t) is.c_str()[k]);
                    }
                  printf("\n");
                  printf("%lu %d\n", is.size(), SHA256_DIGEST_LENGTH);
                }
              if (is != ss)
                {
                  throw hash_fail();
                }
            }
        }
      SHA256_Init(&sha256[connection]);
    }

  // Now deal with the auxillary string
  if (aux.size() != 0)
    {
      if (verbose)
        {
          printf("Auxillary Check: Sending  : %d : ", P.whoami());
          for (unsigned int k= 0; k < aux.size(); k++)
            {
              printf("%02x", (uint8_t) aux.c_str()[k]);
            }
          printf("\n");
        }
      P.send_all(aux, channel);
      for (unsigned int i= 0; i < P.nplayers(); i++)
        {
          if (i != P.whoami())
            {
              string is;
              P.receive_from_player(i, is, channel);
              if (verbose)
                {
                  printf("Auxillary Check: Received : %d : ", i);
                  for (unsigned int k= 0; k < is.size(); k++)
                    {
                      printf("%02x", (uint8_t) is.c_str()[k]);
                    }
                  printf("\n");
                }
              if (is != aux)
                {
                  throw inconsistent_inputs();
                }
            }
        }
    }
  open_cnt[connection]= 0;
}

void Open_Protocol::Open_To_One_Begin(unsigned int player_num,
                                      const vector<Share> &S, Player &P)
{
  if (player_num == P.whoami())
    {
      throw sending_error();
    }

  unsigned long max_len= S.size() * gfp::size() * Share::SD.M.row_dim();

  buff.resize(max_len);

  size_t length= 0;
  for (unsigned int k= 0; k < Share::SD.M.shares_per_player(P.whoami()); k++)
    {
      for (unsigned int i= 0; i < S.size(); i++)
        {
          length+= S[i].a[k].output(buff.get_buffer() + length);
        }
    }
  P.send_to_player(player_num, buff.get_buffer(), length, 0);
}

void Open_Protocol::Open_To_One_End(vector<gfp> &values, const vector<Share> &S,
                                    Player &P)
{
  // Full threshold has no parity check matrix; its inputs use offline_FHE_IO
  if (Share::SD.type == Full)
    {
      throw not_implemented();
    }
  const uint8_t *P_sbuff= 0;
  unsigned int length, p= P.whoami();
  vector<vector<gfp>> vs(Share::SD.Parity[0].size(), vector<gfp>(S.size()));
  int c= 0;
  for (unsigned int j= 0; j < P.nplayers(); j++)
    {
      if (j != p)
        {
          P_sbuff= P.receive_from_player(j, length, 0);
          // The length comes from a peer: check it before parsing
          if (length != Share::SD.M.shares_per_player(j) * S.size() * gfp::size())
            {
              throw invalid_length();
            }
        }
      length= 0;
      for (unsigned int k= 0; k < Share::SD.M.shares_per_player(j); k++)
        {
          if (j == p)
            {
              for (unsigned int i= 0; i < S.size(); i++)
                {
                  vs[c][i]= S[i].a[k];
                }
            }
          else
            {
              for (unsigned int i= 0; i < S.size(); i++)
                {
                  length+= vs[c][i].input(P_sbuff + length);
                }
            }
          c++;
        }
    }
  // We now have the matrix of shares. So check parity and reconstruct the secret
  vector<vector<gfp>> check(Share::SD.Parity.size(), vector<gfp>(vs[0].size()));
  Mul(check, Share::SD.Parity, vs);
  for (unsigned int i= 0; i < S.size(); i++)
    {
      for (unsigned int j= Share::SD.M.col_dim(); j < check.size(); j++)
        {
          if (!check[j][i].is_zero())
            {
              throw receiving_error();
            }
        }
      values[i].assign_zero();
      for (unsigned int j= 0; j < Share::SD.M.col_dim(); j++)
        {
          values[i].add(check[j][i]);
        }
    }
}

void Open_Protocol::Increase_Number_Of_Used_Connections(unsigned int connections){
  // batches reuse connections 3..3+connections-1: track the highest one used, not a running sum
  number_of_used_connections= max(number_of_used_connections, min(3 + connections, (unsigned int) maximum_number_of_ssl_connections));
}