/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include "LaAND.h"
#include "HaAND.h"
#include "OT_Thread_Data.h"
#include "Tools/Crypto.h"
#include "Tools/Fault.h"

void LaAND::make_more(Player &P, int num_online)
{
  extern OT_Thread_Data OTD;

  //P.clocks[2].reset(); P.clocks[2].start(); cout << "\t\tIn LaAND" << endl;
  // First steps 1,2,3
  HA.make_more(P, num_online);
  unsigned int number= HA.get_number();

  triples.resize(number);

  gf2n Delta= aBit::get_Delta();

  list<aBit> get_r= OTD.aBD.get_aShares(num_online, number);
  vector<string> o(P.nplayers());
  unsigned int cnt= 0;
  for (list<aBit>::const_iterator zz= get_r.begin(); zz != get_r.end(); ++zz)
    {
      triples[cnt].x= HA.get_x(cnt);
      triples[cnt].y= HA.get_y(cnt);
      triples[cnt].z= *zz;
      int zt= (triples[cnt].x.get_value() * triples[cnt].y.get_value()) ^ HA.get_v(cnt);
      int et= zt ^ triples[cnt].z.get_value();
      buff.get_buffer()[cnt]= (uint8_t) et;
      // Sets my z value to z+e
      triples[cnt].z.set_value(triples[cnt].z.get_value() ^ et);
      cnt++;
    }

  o[P.whoami()]= string((char *) buff.get_buffer(), cnt);
  tamper(o[P.whoami()], "laand_bits", P.whoami());
  P.Broadcast_Receive(o, true, 2);
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if (i != P.whoami())
        {
          gf2n nk;
          check_length(o[i].size(), number);
          for (unsigned int t= 0; t < number; t++)
            {
              // The players must agree on the bit, so any other byte is refused
              if ((uint8_t) o[i][t] > 1)
                {
                  throw OT_error();
                }
              if ((o[i].c_str()[t]) == 1)
                { // Tweak the key (If there is any bug this is where it is)
                  // As we tweaked the z value above
                  nk.add(triples[t].z.get_Key(i), Delta);
                  triples[t].z.set_Key(i, nk);
                }
            }
        }
    }

  // Step 4
  vector<gf2n> Psi(number);
  for (unsigned int t= 0; t < number; t++)
    {
      Psi[t].assign_zero();
      if (triples[t].y.get_value() == 1)
        {
          Psi[t]= Delta;
        }
      for (unsigned int k= 0; k < P.nplayers(); k++)
        {
          if (k != P.whoami())
            {
              Psi[t].add(triples[t].y.get_Key(k));
              Psi[t].add(triples[t].y.get_MAC(k));
            }
        }
    }

  // Step 5 (Stage 1)
  gf2n U;
  for (unsigned int j= 0; j < P.nplayers(); j++)
    {
      if (j != P.whoami())
        {
          unsigned int pos= 0;
          for (unsigned int t= 0; t < number; t++)
            {
              U.add(HA.get_HKiD(t, j), HA.get_HKi(t, j));
              U.add(Psi[t]);
              pos+= U.output(buff.get_buffer() + pos);
            }
          o[j]= string((char *) buff.get_buffer(), pos);
        }
    }
  tamper(o, "laand_keys", P.whoami());
  P.Send_Distinct_And_Receive(o, 2);

  // Step 5 (Stage 2) and Step 6
  vector<vector<gf2n>> Hv(number, vector<gf2n>(P.nplayers()));
  gf2n H;
  vector<unsigned int> pos(P.nplayers());
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      pos[i]= 0;
    }
  for (unsigned int t= 0; t < number; t++)
    {
      H.assign_zero();
      if (triples[t].x.get_value() == 1)
        {
          H= Psi[t];
        }
      if (triples[t].z.get_value() == 1)
        {
          H.add(Delta);
        }
      for (unsigned int k= 0; k < P.nplayers(); k++)
        {
          if (k != P.whoami())
            {
              H.add(HA.get_HKi(t, k));
              pos[k]+= U.input(o[k], pos[k]);
              if (triples[t].x.get_value() == 0)
                {
                  U.assign_zero();
                }
              U.add(HA.get_HMi(t, k));
              H.add(U);
              H.add(triples[t].z.get_Key(k));
              H.add(triples[t].z.get_MAC(k));
            }
        }
      Hv[t][P.whoami()]= H;
    }
  for (unsigned int k= 0; k < P.nplayers(); k++)
    {
      if (k != P.whoami())
        {
          check_length(o[k].size(), pos[k]);
        }
    }
  Commit_And_Open(Hv, P, true, 2);

  // Step 7
  for (unsigned int t= 0; t < number; t++)
    {
      H.assign_zero();
      for (unsigned int i= 0; i < P.nplayers(); i++)
        {
          H.add(Hv[t][i]);
        }
      if (!H.is_zero())
        {
          throw OT_error();
        }
    }
  P.Check_Broadcast(2);
  //P.clocks[2].stop(); cout << "\t\tLaAND " << P.clocks[2].elapsed() << endl;
}

/* This is a routine for DEBUG purposes only */
void check_triples(Player &P, const vector<aTriple> &ee)
{
  unsigned int sz= ee.size();
  vector<word> x(sz), y(sz), z(sz);
  vector<aBit> xB(sz), yB(sz), zB(sz);
  for (unsigned int i= 0; i < sz; i++)
    {
      xB[i]= ee[i].x;
      yB[i]= ee[i].y;
      zB[i]= ee[i].z;
    }

  P.OP2->Open_Bits(x, xB, P);
  P.OP2->Open_Bits(y, yB, P);
  P.OP2->Open_Bits(z, zB, P);

  for (unsigned int i= 0; i < sz; i++)
    {
      word zz= x[i] * y[i];
      if (zz != z[i])
        {
          throw OT_error();
        }
    }
}
