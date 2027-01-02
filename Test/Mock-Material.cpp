/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

/* FOR TESTS ONLY. One process knows every key and every value, and deals valid material to all players:
 * no network and no offline phase. The batch is marked as mock, so Player.x takes it only with -mock-material.
 *
 *   make -C Test Mock-Material.x
 *   Test/Mock-Material.x -threads 1 -max 1000,100,1000 -maxI 100 -dabits 1000 -circuits 7:10
 *
 * It takes the options that a run prints after "Offline run for this program:". Data/ must hold the
 * keys and the storage settings of all players. -corrupt <type> changes the share of player 0 in the first item of each
 * block of that type and leaves its MAC: triples, squares, bits, masks, mod2, dabits, abits, aands or circuits.
 * For triples, mod2 and aands that is the product; add -a or -b for a factor. dabits is the half mod p, dabits-2 the bit.
 * dpfs changes a correction word of all DPF items for both players, dpfs-0 the one of the first item for player 0 only,
 * dpfs-place its share of the place, dpfs-seed its seed, and dpf-masks its share of the first mask.
 * shuffles changes the first control bit.
 */
#include "GC/Base_Circuits.h"
#include "GC/Garbled.h"
#include "Offline/DPF.h"
#include "Offline/Material_Run.h"
#include "Offline/Shuffles.h"
#include "Offline/offline_subroutines.h"
#include "Processor/Waksman.h"
#include "config.h"
#include <cstdio>
#include <fstream>
#include <iostream>

extern Base_Circuits Global_Circuit_Store;

namespace
{
struct Mock_Circuit : public Base_Garbled_Circuit
{
  using Base_Garbled_Circuit::apply_PRF;
};

PRNG G;
unsigned int n; // players
vector<gfp> mac_keys;
vector<gf2n> Delta;
string corrupt;

const unsigned int step= 1024;

gfp random_gfp()
{
  gfp x;
  x.randomize(G);
  return x;
}

gfp bit_gfp(int bit)
{
  gfp x;
  x.assign(bit);
  return x;
}

int random_bit()
{
  return G.get_uchar() & 1;
}

// One share for each player, with its MACs
vector<Share> deal(const gfp &x, bool wrong= false)
{
  vector<gfp> macs(mac_keys.size());
  for (unsigned int j= 0; j < macs.size(); j++)
    {
      macs[j].mul(mac_keys[j], x);
    }
  vector<Share> s(n);
  make_shares(s, x, macs, G);
  if (wrong)
    {
      vector<gfp> a= s[0].get_shares(), m= s[0].get_macs();
      gfp one;
      one.assign_one();
      a[0].add(one);
      s[0].set_player_and_shares(0, a);
      s[0].set_macs(m);
    }
  return s;
}

vector<Share2> deal2(word x, bool wrong= false)
{
  vector<Share2> s(n);
  make_shares(s, x, G);
  if (wrong)
    {
      s[0].set_share(0, s[0].get_share(0) ^ 1);
    }
  return s;
}

/* Player i holds x_i and, for every other player j, the MAC M_i[j] = K_j[i] + x_i * Delta_j
 * under the key K_j[i] that j holds.
 */
vector<aBit> deal_aBit(int x, bool wrong= false)
{
  vector<aBit> s(n);
  int rest= x;
  for (unsigned int i= 0; i < n; i++)
    {
      const int xi= i + 1 < n ? random_bit() : rest;
      rest^= xi;
      s[i].set_value(xi);
      for (unsigned int j= 0; j < n; j++)
        {
          if (j != i)
            {
              gf2n key;
              key.randomize(G);
              s[j].set_Key(i, key);
              if (xi)
                {
                  key.add(Delta[j]);
                }
              s[i].set_MAC(j, key);
            }
        }
    }
  if (wrong)
    {
      s[0].set_value(1 - s[0].get_value());
    }
  return s;
}

/* What Base_Garbled_Circuit::Garble gives each player. In row (a,b) of an AND gate, entry j holds the label
 * of player j for output 0, plus Delta_j when the masked output is 1, hidden by the PRF of all players.
 */
vector<string> deal_circuit(const Circuit &C, bool wrong)
{
  const unsigned int wires= C.get_nWires();
  uint8_t key[AES_BLK_SIZE];
  G.get_random_bytes(key, sizeof(key));
  MMO mmo;
  mmo.setIV(key);

  vector<int> mask(wires); // the values of lambda
  vector<vector<aBit>> lambda(n, vector<aBit>(wires));
  vector<vector<vector<gf2n>>> k(n, vector<vector<gf2n>>(wires, vector<gf2n>(2)));
  vector<gf2n> one(n);
  for (gf2n &x : one)
    {
      x.randomize(G);
    }
  auto fresh= [&](unsigned int w) {
    mask[w]= random_bit();
    const vector<aBit> s= deal_aBit(mask[w]);
    for (unsigned int i= 0; i < n; i++)
      {
        lambda[i][w]= s[i];
        k[i][w][0].randomize(G);
      }
  };
  unsigned int inputs= 0;
  for (unsigned int i= 0; i < C.num_inputs(); i++)
    {
      inputs+= C.num_iWires(i);
    }
  for (unsigned int w= 0; w < inputs; w++)
    {
      fresh(w);
    }
  for (unsigned int g= 0; g < C.get_nGates(); g++)
    {
      const unsigned int out= C.Gate_Wire_Out(g), u= C.Gate_Wire_In(g, 0);
      const auto type= C.get_GateType(g);
      if (type == AND)
        {
          fresh(out);
          continue;
        }
      mask[out]= mask[u] ^ (type == XOR ? mask[C.Gate_Wire_In(g, 1)] : 0);
      for (unsigned int i= 0; i < n; i++)
        {
          lambda[i][out]= lambda[i][u];
          k[i][out][0]= k[i][u][0];
          if (type == XOR)
            {
              lambda[i][out].add(lambda[i][C.Gate_Wire_In(g, 1)]);
              k[i][out][0].add(k[i][C.Gate_Wire_In(g, 1)][0]);
            }
          else if (type == INV)
            {
              k[i][out][0].add(one[i]);
            }
          else if (type != EQW)
            {
              throw circuit_error();
            }
        }
    }
  for (unsigned int i= 0; i < n; i++)
    {
      for (unsigned int w= 0; w < wires; w++)
        {
          k[i][w][1].add(k[i][w][0], Delta[i]);
        }
    }

  Mock_Circuit garbled;
  garbled.set_mmo(mmo);
  vector<vector<vector<vector<gf2n>>>> tables(C.num_AND_gates(), vector<vector<vector<gf2n>>>(2, vector<vector<gf2n>>(2, vector<gf2n>(n))));
  vector<gf2n> prf(n);
  for (unsigned int g= 0; g < tables.size(); g++)
    {
      const unsigned int gate= C.get_nth_AND_Gate(g);
      const unsigned int u= C.Gate_Wire_In(gate, 0), v= C.Gate_Wire_In(gate, 1), w= C.Gate_Wire_Out(gate);
      for (int a= 0; a < 2; a++)
        {
          for (int b= 0; b < 2; b++)
            {
              vector<gf2n> &row= tables[g][a][b];
              const int out= ((mask[u] ^ a) & (mask[v] ^ b)) ^ mask[w];
              for (unsigned int j= 0; j < n; j++)
                {
                  row[j]= k[j][w][out];
                }
              for (unsigned int i= 0; i < n; i++)
                {
                  garbled.apply_PRF(prf, k[i][u][a], k[i][v][b], g);
                  for (unsigned int j= 0; j < n; j++)
                    {
                      row[j].add(prf[j]);
                    }
                }
            }
        }
    }
  for (unsigned int i= 0; i < n; i++)
    {
      one[i].add(Delta[i]);
    }
  garbled.set_one_label(one);

  vector<string> all(n);
  for (unsigned int i= 0; i < n; i++)
    {
      auto mine= tables;
      if (wrong && i == 0)
        {
          for (unsigned int row= 0; row < 4; row++)
            {
              gf2n change;
              change.assign_one();
              mine.at(0)[row / 2][row % 2][0].add(change);
            }
        }
      garbled.set_lambda(lambda[i]);
      garbled.set_k(k[i]);
      garbled.set_gab(mine);
      all[i]= garbled.output();
    }
  return all;
}

// A DPF in key form for a random place: share i of the place and key i to player i
vector<string> deal_dpf(unsigned int bits, bool wrong_0, bool wrong_1, bool wrong_r, bool wrong_seed)
{
  DPF_Item items[2];
  uint8_t seeds[2][16];
  G.get_random_bytes(seeds[0], sizeof(seeds));
  const int place= G.get_uint() & ((1U << bits) - 1);
  gfp r, one;
  r.assign(place);
  one.assign_one();
  vector<gfp> values= {one};
  values.insert(values.end(), mac_keys.begin(), mac_keys.end());
  const vector<Share> s= deal(r, wrong_r);
  items[0].n= items[1].n= bits;
  DPF_Item::make_keys(items, place, values, seeds);
  vector<string> all(2);
  for (unsigned int i= 0; i < 2; i++)
    {
      items[i].r= s[i];
      items[i].common[1]^= i == 0 ? wrong_0 : wrong_1; // in the correction of the seed at the root
      items[0].seed[1]^= i == 0 && wrong_seed;
      items[i].output(all[i]);
    }
  return all;
}

vector<string> deal_dpf_mask(bool wrong)
{
  gfp x;
  x.assign((word)(G.get_word() >> (64 - DPF_Mask::bits)));
  const vector<Share> t= deal(bit_gfp(random_bit())), s= deal(x, wrong);
  string id(16, 0);
  G.get_random_bytes((uint8_t *) &id[0], id.size());
  vector<string> all(2);
  for (unsigned int i= 0; i < 2; i++)
    {
      DPF_Mask{t[i], s[i], id}.output(all[i]);
    }
  return all;
}

// Calls make(items) until amount items are made
template<class F>
void in_steps(unsigned int amount, F make)
{
  for (unsigned int done= 0; done < amount; done+= step)
    {
      make(min(step, amount - done));
    }
}

void deal_all(vector<Material_Run> &runs, unsigned int t, const unsigned int *amounts, const map<unsigned int, unsigned int> &circuits)
{
  // Adds one sharing: share i to list i
  auto add= [](vector<list<Share>> &lists, const vector<Share> &s) {
    for (unsigned int i= 0; i < n; i++)
      {
        lists[i].push_back(s[i]);
      }
  };
  in_steps(amounts[0], [&](unsigned int items) {
    vector<list<Share>> a(n), b(n), c(n);
    for (unsigned int l= 0; l < items; l++)
      {
        const gfp x= random_gfp(), y= random_gfp();
        gfp z;
        z.mul(x, y);
        add(a, deal(x, corrupt == "triples-a" && l == 0));
        add(b, deal(y, corrupt == "triples-b" && l == 0));
        add(c, deal(z, corrupt == "triples" && l == 0));
      }
    for (unsigned int i= 0; i < n; i++)
      {
        runs[i].put_triples(t, a[i], b[i], c[i]);
      }
  });
  in_steps(amounts[1], [&](unsigned int items) {
    vector<list<Share>> a(n), b(n);
    for (unsigned int l= 0; l < items; l++)
      {
        const gfp x= random_gfp();
        gfp z;
        z.mul(x, x);
        add(a, deal(x));
        add(b, deal(z, corrupt == "squares" && l == 0));
      }
    for (unsigned int i= 0; i < n; i++)
      {
        runs[i].put_squares(t, a[i], b[i]);
      }
  });
  in_steps(amounts[2], [&](unsigned int items) {
    vector<list<Share>> b(n);
    for (unsigned int l= 0; l < items; l++)
      {
        add(b, deal(bit_gfp(random_bit()), corrupt == "bits" && l == 0));
      }
    for (unsigned int i= 0; i < n; i++)
      {
        runs[i].put_bits(t, b[i]);
      }
  });
  for (unsigned int owner= 0; owner < n; owner++)
    {
      in_steps(amounts[3], [&](unsigned int items) {
        vector<list<Share>> a(n);
        list<gfp> clear, none;
        for (unsigned int l= 0; l < items; l++)
          {
            clear.push_back(random_gfp());
            add(a, deal(clear.back(), corrupt == "masks" && l == 0));
          }
        for (unsigned int i= 0; i < n; i++)
          {
            runs[i].put_masks(t, owner, a[i], i == owner ? clear : none);
          }
      });
    }
  in_steps(amounts[4], [&](unsigned int items) {
    vector<list<vector<Share2>>> all(n);
    for (unsigned int l= 0; l < items; l++)
      {
        const word x= G.get_word(), y= G.get_word();
        const vector<Share2> a= deal2(x, corrupt == "mod2-a" && l == 0), b= deal2(y, corrupt == "mod2-b" && l == 0), c= deal2(x & y, corrupt == "mod2" && l == 0);
        for (unsigned int i= 0; i < n; i++)
          {
            all[i].push_back({a[i], b[i], c[i]});
          }
      }
    for (unsigned int i= 0; i < n; i++)
      {
        runs[i].put_mod2(t, all[i]);
      }
  });
  in_steps(amounts[5], [&](unsigned int items) {
    vector<vector<Share>> bp(n);
    vector<vector<Share2>> b2(n);
    vector<vector<aBit>> ba(n);
    for (unsigned int l= 0; l < items; l++)
      {
        const int x= random_bit();
        const vector<Share> s= deal(bit_gfp(x), corrupt == "dabits" && l == 0);
        for (unsigned int i= 0; i < n; i++)
          {
            bp[i].push_back(s[i]);
          }
        if (Share::SD.Etype == HSS)
          {
            const vector<aBit> s2= deal_aBit(x, corrupt == "dabits-2" && l == 0);
            for (unsigned int i= 0; i < n; i++)
              {
                ba[i].push_back(s2[i]);
              }
          }
        else
          {
            const vector<Share2> s2= deal2(x, corrupt == "dabits-2" && l == 0);
            for (unsigned int i= 0; i < n; i++)
              {
                b2[i].push_back(s2[i]);
                b2[i].back().mul(s2[i], 1ULL); // circuits need a single bit to have nothing in the other 63
              }
          }
      }
    for (unsigned int i= 0; i < n; i++)
      {
        Share::SD.Etype == HSS ? runs[i].put_daBits(t, bp[i], ba[i]) : runs[i].put_daBits(t, bp[i], b2[i]);
      }
  });
  in_steps(amounts[6], [&](unsigned int items) {
    vector<list<aBit>> all(n);
    for (unsigned int l= 0; l < items; l++)
      {
        const vector<aBit> s= deal_aBit(random_bit(), corrupt == "abits" && l == 0);
        for (unsigned int i= 0; i < n; i++)
          {
            all[i].push_back(s[i]);
          }
      }
    for (unsigned int i= 0; i < n; i++)
      {
        runs[i].put_aBits(t, all[i]);
      }
  });
  in_steps(amounts[7], [&](unsigned int items) {
    vector<list<aTriple>> all(n);
    for (unsigned int l= 0; l < items; l++)
      {
        const int x= random_bit(), y= random_bit();
        const vector<aBit> a= deal_aBit(x, corrupt == "aands-a" && l == 0), b= deal_aBit(y, corrupt == "aands-b" && l == 0), c= deal_aBit(x & y, corrupt == "aands" && l == 0);
        for (unsigned int i= 0; i < n; i++)
          {
            all[i].push_back({a[i], b[i], c[i]});
          }
      }
    for (unsigned int i= 0; i < n; i++)
      {
        runs[i].put_aANDs(t, all[i]);
      }
  });
  for (const auto &c : circuits)
    {
      for (unsigned int l= 0; l < c.second; l++)
        {
          const vector<string> all= deal_circuit(Global_Circuit_Store.Circuits[c.first], corrupt == "circuits");
          for (unsigned int i= 0; i < n; i++)
            {
              runs[i].put_circuits(t, c.first, {1, all[i]});
            }
        }
    }
  auto deal_dpfs= [&](unsigned int type, unsigned int bits, unsigned int amount) {
    in_steps(amount, [&](unsigned int items) {
      vector<vector<string>> all(n);
      for (unsigned int l= 0; l < items; l++)
        {
          const bool both= corrupt == "dpfs";
          const vector<string> s= type == MATERIAL_DPF ? deal_dpf(bits, both || (corrupt == "dpfs-0" && l == 0), both, corrupt == "dpfs-place" && l == 0, corrupt == "dpfs-seed" && l == 0) : deal_dpf_mask(corrupt == "dpf-masks" && l == 0);
          for (unsigned int i= 0; i < n; i++)
            {
              all[i].push_back(s[i]);
            }
        }
      for (unsigned int i= 0; i < n; i++)
        {
          runs[i].put_dpfs(type, bits, t, all[i]);
        }
    });
  };
  for (const auto &d : runs[0].dpfs)
    {
      deal_dpfs(MATERIAL_DPF, d.first, d.second);
    }
  deal_dpfs(MATERIAL_DPF_MASK, 0, runs[0].dpf_masks);
  for (const auto &s : runs[0].shuffles)
    {
      for (unsigned int l= 0; l < s.second; l++)
        {
          vector<Material_Block> blocks(n, {1, ""});
          for (unsigned int k= 0; k < enough_players().size(); k++)
            {
              for (uint8_t bit : waksman_bits(uniform_permutation(s.first, G)))
                {
                  const vector<Share> shares= deal(bit_gfp(bit), corrupt == "shuffles" && blocks[0].data.empty());
                  for (unsigned int i= 0; i < n; i++)
                    {
                      const size_t at= blocks[i].data.size();
                      blocks[i].data.resize(at + Share::size(i));
                      shares[i].output((uint8_t *) &blocks[i].data[at]);
                    }
                }
            }
          for (unsigned int i= 0; i < n; i++)
            {
              runs[i].put_shuffles(t, s.first, blocks[i]);
            }
        }
    }
}
} // namespace

int main(int argc, char **argv)
{
  unsigned int threads= 1, amounts[8]= {0, 0, 0, 0, 0, 0, 0, 0}, dpf_masks= 0;
  map<unsigned int, unsigned int> circuits, dpfs, shuffles;
  bool good= argc > 1 && argc % 2 == 1;
  for (int a= 1; good && a < argc; a+= 2)
    {
      const string name= argv[a], value= argv[a + 1];
      const map<string, unsigned int *> numbers= {{"-threads", &threads}, {"-maxI", amounts + 3}, {"-mod2", amounts + 4}, {"-dabits", amounts + 5}, {"-abits", amounts + 6}, {"-aands", amounts + 7}, {"-dpf-masks", &dpf_masks}};
      if (value.empty() || (name != "-corrupt" && value.find('-') != string::npos))
        {
          good= false;
        }
      else if (numbers.count(name))
        {
          good= sscanf(value.c_str(), "%u", numbers.at(name)) == 1;
        }
      else if (name == "-max")
        {
          good= sscanf(value.c_str(), "%u,%u,%u", amounts, amounts + 1, amounts + 2) == 3;
        }
      else if (name == "-circuits" || name == "-dpfs" || name == "-shuffles")
        {
          istringstream items(value);
          for (string item; getline(items, item, ',');)
            {
              unsigned int number, amount;
              good= good && sscanf(item.c_str(), "%u:%u", &number, &amount) == 2;
              if (good)
                {
                  (name == "-dpfs" ? dpfs : name == "-shuffles" ? shuffles : circuits)[number]= amount;
                }
            }
        }
      else if (name == "-corrupt")
        {
          corrupt= value;
          good= string(" triples triples-a triples-b squares bits masks mod2 mod2-a mod2-b dabits dabits-2 abits aands aands-a aands-b circuits dpfs dpfs-0 dpfs-place dpfs-seed dpf-masks shuffles ").find(" " + value + " ") != string::npos;
        }
      else
        {
          good= name == "-mode" && value == "offline"; // so that the options a run prints can be given as they are
        }
    }
  if (!good)
    {
      cerr << "usage: see the top of Test/Mock-Material.cpp" << endl;
      return 1;
    }

  SystemData SD("Data/NetworkData.txt");
  n= SD.n;
  ifstream in("Data/SharingData.txt");
  bigint p;
  in >> p;
  gfp::init_field(p);
  ShareData ShD;
  in >> ShD;
  if (!in || ShD.M.nplayers() != n)
    {
      throw file_error("Data/SharingData.txt");
    }
  Share::init_share_data(ShD);
  const bool OT= ShD.Etype == HSS;
  if (OT ? amounts[4] > 0 : amounts[6] + amounts[7] > 0 || !circuits.empty())
    {
      throw runtime_error("-mod2 is for sets without OT, -abits, -aands and -circuits are for sets with OT");
    }
  if ((dpf_masks > 0 || !dpfs.empty()) && (n != 2 || ShD.type != Full))
    {
      throw runtime_error("-dpfs and -dpf-masks are for two players with full threshold");
    }
  if (!dpfs.empty() && (dpfs.begin()->first < 1 || dpfs.rbegin()->first > DPF_Item::max_n))
    {
      throw runtime_error("-dpfs: 1 to 20 bits");
    }
  if (!OT)
    {
      ifstream in2("Data/SharingData2.txt");
      ShareData2 ShD2;
      in2 >> ShD2;
      if (!in2)
        {
          throw file_error("Data/SharingData2.txt");
        }
      Share2::init_share_data(ShD2);
    }
  aBit::set_nplayers(n);
  Global_Circuit_Store.initialize(gfp::pr());
  for (const auto &c : circuits)
    {
      if (!Global_Circuit_Store.exists(c.first))
        {
          throw runtime_error("there is no circuit " + to_string(c.first));
        }
    }
  G.ReSeed(0);

  char id[33];
  for (unsigned int i= 0; i < 16; i++)
    {
      snprintf(id + 2 * i, 3, "%02x", G.get_uchar());
    }
  vector<Material_Run> runs(n);
  mac_keys.resize(ShD.nmacs);
  for (gfp &x : mac_keys)
    {
      x.assign_zero();
    }
  for (unsigned int i= 0; i < n; i++)
    {
      const string name= "Data/MKey-" + to_string(i) + ".key";
      ifstream key(name);
      vector<gfp> share(ShD.nmacs);
      for (unsigned int j= 0; j < share.size(); j++)
        {
          key >> share[j];
          mac_keys[j].add(share[j]);
        }
      if (!key)
        {
          throw file_error(name);
        }
      runs[i].start_mock(i, SD, share, threads, id);
      runs[i].dpfs= dpfs;
      runs[i].shuffles= shuffles;
      runs[i].dpf_masks= dpf_masks;
      if (OT)
        {
          Delta.push_back(aBit::get_Delta()); // start_mock set the one of player i
        }
    }
  for (unsigned int t= 0; t < threads; t++)
    {
      deal_all(runs, t, amounts, circuits);
    }
  for (unsigned int i= 0; i < n; i++)
    {
      if (OT)
        {
          aBit::set_nplayers(n, i, Delta[i]); // finish compares it with the choice bits of player i
        }
      runs[i].finish();
    }
  return 0;
}
