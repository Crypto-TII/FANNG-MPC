/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

/* The tree of a DPF against the numbers of Test/dpf-vectors.py, value and MAC, for one MAC key; then the
 * stored forms, and ranges against the whole domain.
 */
#include "Offline/DPF.h"
#include "Tools/Crypto.h"
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>

int bad= 0;

void check(bool ok, const string &what)
{
  cout << (ok ? "ok: " : "FAIL: ") << what << endl;
  bad+= !ok;
}

const struct
{
  unsigned int n, r, player;
  const char *hash; // SHA-256 of all values: 16 bytes each, for each place the value, then its MAC
} all_places[]= {
    {1, 1, 0, "9d842997ce94003d625a5ee747919f5ecb4157aee1b2cdd13283c28b3155cb60"},
    {1, 1, 1, "1985335a6256282862b4ecd4ac3de26f3a496817f74f94cf67fc426f3df966f6"},
    {3, 5, 0, "9af89bd00b1c9d65a4d5fe4052f938a06ea37e61ce76820569236684c8a5564f"},
    {3, 5, 1, "b06e59500c8cd8e6e24fefc07a737a055532c13eea170bbb51aa762ef1d5159b"},
    {8, 200, 0, "381967a5ac2034ca37f9f3a2b92b3a68c4defe906f5249124d62288c4421b273"},
    {8, 200, 1, "b29d24d64a36fd90b995d7dc637d9e5de8958022ce876c734658bcd70db3172b"},
};

const unsigned int far_r= 777777; // with 20 bits
const struct
{
  unsigned int v, player;
  const char *value, *mac;
} places[]= {
    {0, 0, "130042532946766488463187428572221310305", "86492732619870706794477783434493346453"},
    {0, 1, "40098650513702743268499875143665875616", "83648450840598524937209520281393839468"},
    {777776, 0, "67835628232437978655634361271553234160", "100099666088517231191999794244183439078"},
    {777776, 1, "102305555228031253076052942444333951761", "70041517371952000539687509471703746843"},
    {777777, 0, "138191347905615217091963414758088614524", "98947922764556592474704859101849947784"},
    {777777, 1, "31949835554854014639723888957798571398", "95391117899179374138828752361571459977"},
    {777778, 0, "61787971978677586056661205086511126326", "6748495082461694368490914133974457538"},
    {777778, 1, "108353211481791645675026098629376059595", "163392688378007537363196389581912728383"},
    {1048575, 0, "65992256806089961869480379846983909864", "125792387112992653190293123115539846397"},
    {1048575, 1, "104148926654379269862206923868903276057", "44348796347476578541394180600347339524"},
};

bigint number(const gfp &x)
{
  bigint b;
  to_bigint(b, x);
  return b;
}

string hash_of(const vector<gfp> &values)
{
  string data;
  for (const gfp &x : values)
    {
      const bigint b= number(x);
      for (unsigned int i= 0; i < 16; i++)
        {
          data+= (char) (bigint(b >> (8 * i)).get_ui() & 255);
        }
    }
  ostringstream s;
  for (unsigned char c : Hash(data))
    {
      s << hex << setw(2) << setfill('0') << (int) c;
    }
  return s.str();
}

int main()
{
  gfp::init_field(bigint("170141183460469231731687303715887185921")); // set 18
  ShareData SD;
  SD.Initialize_Full_Threshold(2);
  Share::init_share_data(SD);

  gfp one;
  one.assign_one();
  const vector<gfp> values= {one, gfp(bigint("24197857203266734881846307747534221840"))}; // 0x123456789abcdef0fedcba9876543210
  uint8_t seeds[2][16];
  for (unsigned int i= 0; i < 16; i++)
    {
      seeds[0][i]= i;
      seeds[1][i]= 100 + i;
    }
  DPF_Item items[2];
  auto deal= [&](unsigned int n, unsigned int r) {
    items[0].n= items[1].n= n;
    items[0].r= Share(0);
    items[1].r= Share(1);
    DPF_Item::make_keys(items, r, values, seeds);
  };

  for (const auto &t : all_places)
    {
      deal(t.n, t.r);
      const unsigned int size= 1 << t.n;
      const string name= to_string(t.n) + " bits, player " + to_string(t.player);
      vector<gfp> out(2 * size);
      items[t.player].evaluate(out.data(), 0, size);
      check(hash_of(out) == t.hash, name + ": all places");

      bool same= true;
      for (unsigned int first= 0; first < size; first+= 1 + size / 16)
        {
          for (unsigned int count= 1; first + count <= size; count+= 1 + size / 16)
            {
              vector<gfp> part(2 * count);
              items[t.player].evaluate(part.data(), first, count);
              same= same && equal(part.begin(), part.end(), out.begin() + 2 * first);
            }
        }
      check(same, name + ": ranges");

      string stored;
      size_t at= 0;
      items[t.player].output(stored);
      DPF_Item table= items[t.player], back, back_table;
      const size_t key_size= stored.size();
      table.table= out;
      table.common= string(16, 'x');
      table.output(stored);
      back.input(stored, at, t.player, t.n);
      check(at == key_size, name + ": length of a key, " + to_string(key_size) + " bytes");
      back_table.input(stored, at, t.player, t.n);
      vector<gfp> again(2 * size), again_table(2 * size);
      back.evaluate(again.data(), 0, size);
      back_table.evaluate(again_table.data(), 0, size);
      check(at == stored.size() && again == out && again_table == out && back.common == items[t.player].common, name + ": stored and read");
      bool refused= false;
      try
        {
          at= 0;
          back.input(stored, at, 1 - t.player, t.n);
        }
      catch (exception &)
        {
          refused= true;
        }
      check(refused, name + ": refused for the other player");
    }

  deal(20, far_r);
  for (const auto &t : places)
    {
      gfp out[2];
      items[t.player].evaluate(out, t.v, 1);
      check(number(out[0]) == bigint(t.value) && number(out[1]) == bigint(t.mac), "20 bits, player " + to_string(t.player) + ", place " + to_string(t.v));
    }
  return bad != 0;
}
