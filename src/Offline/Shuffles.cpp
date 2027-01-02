/*
Copyright (c) 2027, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Shuffles.h"
#include "DPF.h"
#include "LSSS/Open_Protocol.h"
#include "Material_Run.h"
#include "Material_Use.h"
#include "Processor/Waksman.h"
#include "Tools/Fault.h"
#include <algorithm>

extern vector<sacrificed_data> SacrificeD;

vector<unsigned int> enough_players()
{
  const unsigned int n= Share::SD.M.nplayers();
  for (unsigned int size= 1; size <= n; size++)
    {
      vector<int> in(n);
      fill(in.begin(), in.begin() + size, 1);
      do
        {
          if (Share::SD.M.check_qualified(in))
            {
              vector<unsigned int> players;
              for (unsigned int i= 0; i < n; i++)
                {
                  if (in[i])
                    {
                      players.push_back(i);
                    }
                }
              return players;
            }
        }
      while (prev_permutation(in.begin(), in.end()));
    }
  throw invalid_params();
}

size_t shuffle_size(unsigned int n)
{
  return enough_players().size() * waksman_size(n);
}

// The player gives these values, all others an empty vector. As Processor_IO::private_input
static void private_input(vector<Share> &shares, const vector<gfp> &values, size_t count, unsigned int player,
                          int thread, Player &P, offline_control_data &OCD)
{
  Wait_For_Preproc(DATA_INPUT_MASK, count, thread, OCD, player);
  IO_data &masks= SacrificeD[thread].ID;
  const bool mine= player == P.whoami();
  string message;
  if (mine)
    {
      stringstream ss;
      for (size_t i= 0; i < count; i++)
        {
          gfp x= values[i];
          x.sub(masks.opened_ios.front());
          masks.opened_ios.pop_front();
          x.output(ss, false);
        }
      message= ss.str();
      P.send_all(message, 1);
    }
  else
    {
      P.receive_from_player(player, message, 1);
      check_length(message.size(), count * gfp::size());
    }
  unsigned long pos= 0;
  for (size_t i= 0; i < count; i++)
    {
      gfp x;
      pos+= x.input(message, pos);
      shares.push_back(Share(P.whoami()));
      shares.back().add(masks.ios[player].front(), x, P.get_mac_keys());
      masks.ios[player].pop_front();
    }
}

void make_and_store_shuffles(int thread, Player &P, offline_control_data &OCD)
{
  const vector<unsigned int> givers= enough_players();
  PRNG G;
  G.ReSeed(thread);
  for (const auto &s : material_run.shuffles)
    {
      const unsigned int n= s.first, switches= waksman_size(n), size= switches * givers.size();
      const unsigned int at_once= min(1024U, max(1U, 40000 / size)); // about 100000 openings in a round
      for (unsigned int made= 0; made < s.second;)
        {
          const unsigned int items= min(at_once, s.second - made);
          vector<Share> bits; // for each giver the networks of all items
          for (unsigned int player : givers)
            {
              vector<gfp> values;
              if (player == P.whoami())
                {
                  for (unsigned int i= 0; i < items; i++)
                    {
                      for (uint8_t bit : waksman_bits(uniform_permutation(n, G)))
                        {
                          values.push_back(gfp(int(bit)));
                        }
                    }
                  if (fault("wrong_stored_shuffle", P.whoami()))
                    {
                      values.back().assign(2);
                    }
                }
              private_input(bits, values, (size_t) items * switches, player, thread, P, OCD);
            }
          // b * b - b is 0 only for bits. Nothing is stored before all of them passed, and every opening its MAC check
          vector<Share> zeros= multiply(bits, bits, thread, P, OCD);
          for (size_t i= 0; i < zeros.size(); i++)
            {
              zeros[i].sub(bits[i]);
            }
          vector<gfp> opened;
          P.OP->Open_To_All_Begin(opened, zeros, P, 0);
          P.OP->Open_To_All_End(opened, zeros, P, 0);
          P.OP->RunOpenCheck(P, "", 0);
          for (const gfp &x : opened)
            {
              if (!x.is_zero())
                {
                  throw runtime_error("a control bit of a shuffle is not 0 or 1");
                }
            }
          Material_Block block= {items, ""};
          block.data.resize((size_t) items * size * Share::size(P.whoami()));
          uint8_t *at= (uint8_t *) &block.data[0];
          for (unsigned int i= 0; i < items; i++)
            {
              for (unsigned int k= 0; k < givers.size(); k++)
                {
                  for (unsigned int j= 0; j < switches; j++)
                    {
                      at+= bits[((size_t) k * items + i) * switches + j].output(at);
                    }
                }
            }
          material_run.put_shuffles(thread, n, block);
          made+= items;
        }
    }
}

void take_shuffle(vector<Share> &bits, unsigned int n, int thread, unsigned int me)
{
  if (material_run.mode != Run_Mode::online)
    {
      throw runtime_error("stored shuffles come from a batch: run with -mode online");
    }
  const size_t size= shuffle_size(n);
  const string item= material_run.take_shuffle(thread, n, size * Share::size(me));
  material_use.count(MATERIAL_SHUFFLE, n, 1);
  const uint8_t *at= (const uint8_t *) item.data();
  bits.assign(size, Share(me));
  for (Share &b : bits)
    {
      if (*at != me)
        {
          throw runtime_error("a stored block belongs to another player");
        }
      at+= b.input(at);
    }
}
