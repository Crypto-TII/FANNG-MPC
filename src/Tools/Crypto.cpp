/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include "Crypto.h"

#include <iomanip>
#include <iostream>
using namespace std;
#include <openssl/sha.h>

#include "Math/gf2n.h"
#include "Tools/Fault.h"

string Hash(const string &data)
{
  unsigned char hash[SHA256_DIGEST_LENGTH];
  SHA256_CTX sha256;
  SHA256_Init(&sha256);
  SHA256_Update(&sha256, data.c_str(), data.size());
  SHA256_Final(hash, &sha256);
  string ss((char *) hash, SHA256_DIGEST_LENGTH);
  return ss;
}

/* SHA-256 of a fixed label, the player number, the length of the data, the data and the randomness.
 * The first three have a fixed size, so two different inputs never give the same bytes to hash.
 *   open= data || randomness
 */
static string commitment(unsigned int player, const string &open)
{
  static const char label[]= "FANNG-MPC commitment";
  uint64_t head[2]= {player, open.size() - SEED_SIZE};
  unsigned char hash[SHA256_DIGEST_LENGTH];
  SHA256_CTX sha256;
  SHA256_Init(&sha256);
  SHA256_Update(&sha256, label, sizeof(label));
  SHA256_Update(&sha256, head, sizeof(head));
  SHA256_Update(&sha256, open.c_str(), open.size());
  SHA256_Final(hash, &sha256);
  return string((char *) hash, SHA256_DIGEST_LENGTH);
}

void Commit(string &comm, string &open, const string &data, unsigned int player, PRNG &G)
{
  uint8_t random[SEED_SIZE];
  G.get_random_bytes(random, SEED_SIZE);
  open= data + string((char *) random, SEED_SIZE);
  if (data.size() > 0 && fault("short_committed_data", player))
    {
      open.erase(0, 1);
    }
  comm= commitment(player, open);
}

bool Open(string &data, const string &comm, const string &open, unsigned int player, unsigned long length)
{
  if (open.size() != length + SEED_SIZE || commitment(player, open) != comm)
    {
      return false;
    }
  data= open.substr(0, length);
  return true;
}

void Create_Random(gfp &ans, Player &P, int connection)
{
  vector<string> Comm_e(P.nplayers());
  vector<string> Open_e(P.nplayers());

  ans.randomize(P.G);
  string ee(gfp::size(), ' ');
  ans.output(ee, 0);
  Commit(Comm_e[P.whoami()], Open_e[P.whoami()], ee, P.whoami(), P.G);

  P.Broadcast_Receive(Comm_e, false, connection);
  P.Broadcast_Receive(Open_e, false, connection);

  gfp e;
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if (i != P.whoami())
        {
          if (!Open(ee, Comm_e[i], Open_e[i], i, gfp::size()))
            {
              throw invalid_commitment();
            }
          e.input(ee, 0);
          ans.add(ans, e);
        }
    }
}

void Create_Random_Seed(uint8_t *seed, int len, Player &P, int connection)
{
  vector<string> Comm_e(P.nplayers());
  vector<string> Open_e(P.nplayers());

  P.G.get_random_bytes(seed, len);

  string ss((char *) seed, len);
  Commit(Comm_e[P.whoami()], Open_e[P.whoami()], ss, P.whoami(), P.G);

  P.Broadcast_Receive(Comm_e, false, connection);
  P.Broadcast_Receive(Open_e, false, connection);

  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if (i != P.whoami())
        {
          string ee;
          if (!Open(ee, Comm_e[i], Open_e[i], i, len))
            {
              throw invalid_commitment();
            }
          for (int j= 0; j < len; j++)
            {
              seed[j]^= (ee.c_str())[j];
            }
        }
    }
}

template<class T>
void Commit_And_Open(vector<T> &data, Player &P, bool check, int connection)
{
  vector<string> Comm_data(P.nplayers());
  vector<string> Open_data(P.nplayers());

  string ee(T::size(), ' ');
  data[P.whoami()].output(ee, 0);

  Commit(Comm_data[P.whoami()], Open_data[P.whoami()], ee, P.whoami(), P.G);

  P.Broadcast_Receive(Comm_data, check, connection);
  P.Broadcast_Receive(Open_data, check, connection);

  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if (i != P.whoami())
        {
          if (!Open(ee, Comm_data[i], Open_data[i], i, T::size()))
            {
              throw invalid_commitment();
            }
          data[i].input(ee, 0);
        }
    }
}

template<>
void Commit_And_Open(vector<string> &data, Player &P, bool check, int connection)
{
  vector<string> Comm_data(P.nplayers());
  vector<string> Open_data(P.nplayers());

  Commit(Comm_data[P.whoami()], Open_data[P.whoami()], data[P.whoami()], P.whoami(), P.G);

#ifdef FANNG_FAULT_INJECTION
  string comm, open;
  if (connection == 0 && fault("two_commitments", P.whoami()))
    {
      Commit(comm, open, data[P.whoami()], P.whoami(), P.G);
    }
  for_last_player()= comm;
  P.Broadcast_Receive(Comm_data, check, connection);
  for_last_player()= open;
  P.Broadcast_Receive(Open_data, check, connection);
  for_last_player()= "";
#else
  P.Broadcast_Receive(Comm_data, check, connection);
  P.Broadcast_Receive(Open_data, check, connection);
#endif

  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if (i != P.whoami())
        {
          if (!Open(data[i], Comm_data[i], Open_data[i], i, data[P.whoami()].size()))
            {
              throw invalid_commitment();
            }
        }
    }
}

template<class T>
void Commit_And_Open(vector<vector<T>> &data, Player &P, bool check, int connection)
{
  vector<string> Comm_data(P.nplayers());
  vector<string> Open_data(P.nplayers());

  string ee(T::size() * data.size(), ' ');
  unsigned int pos= 0;
  for (unsigned int j= 0; j < data.size(); j++)
    {
      pos+= data[j][P.whoami()].output(ee, pos);
    }
  Commit(Comm_data[P.whoami()], Open_data[P.whoami()], ee, P.whoami(), P.G);

  P.Broadcast_Receive(Comm_data, check, connection);
  P.Broadcast_Receive(Open_data, check, connection);

  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if (i != P.whoami())
        {
          if (!Open(ee, Comm_data[i], Open_data[i], i, T::size() * data.size()))
            {
              throw invalid_commitment();
            }
          pos= 0;
          for (unsigned int j= 0; j < data.size(); j++)
            {
              pos+= data[j][i].input(ee, pos);
            }
        }
    }
}

template void Commit_And_Open(vector<gfp> &data, Player &P, bool check, int connection);
template void Commit_And_Open(vector<gf2n> &data, Player &P, bool check, int connection);
template void Commit_And_Open(vector<vector<gfp>> &data, Player &P, bool check, int connection);
template void Commit_And_Open(vector<vector<gf2n>> &data, Player &P, bool check, int connection);
