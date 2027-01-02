/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include "Processor_IO.h"
#include "Processor.h"
#include "Offline/Shuffles.h"
#include "Tools/Fault.h"
#include "Waksman.h"

#include <unistd.h>

extern vector<sacrificed_data> SacrificeD;

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::Common_Subroutine_I(unsigned int player, unsigned int channel,
                                                      unsigned int number,
                                                      Processor<SRegint, SBit> &Proc, Player &P,
                                                      Machine<SRegint, SBit> &machine,
                                                      offline_control_data &OCD,
                                                      const vector<gfp> *values)
{
  int thread= Proc.get_thread_num();

  Wait_For_Preproc(DATA_INPUT_MASK, number, thread, OCD, player);

  epsilon.resize(number);
  rshares.resize(number);

  if (player == P.whoami())
    {
      for (unsigned int i= 0; i < number; i++)
        {
          epsilon[i]= values ? values->at(i) : machine.get_IO().private_input_gfp(channel);
        }
    }

  stringstream ss;

  OCD.OCD_mutex[thread].lock();

  for (unsigned int i= 0; i < number; i++)
    {
      rshares[i]= SacrificeD[thread].ID.ios[player].front();
      SacrificeD[thread].ID.ios[player].pop_front();
    }

  if (player == P.whoami())
    {
      for (unsigned int i= 0; i < number; i++)
        {
          epsilon[i].sub(SacrificeD[thread].ID.opened_ios.front());
          SacrificeD[thread].ID.opened_ios.pop_front();
          epsilon[i].output(ss, false);
        }
    }
  OCD.OCD_mutex[thread].unlock();
#ifdef BENCH_OFFLINE
  P.inputs+= number;
#endif
  Proc.increment_counters(Share::SD.M.shares_per_player(P.whoami()));

  if (player == P.whoami())
    {
      // Send via Channel 1 to ensure does not conflict with START/STOP OPENs
      string message= ss.str();
      tamper(message, "private_input", P.whoami());
      if (fault("large_private_input", P.whoami()))
        {
          message.replace(0, gfp::size(), gfp::size(), '\xFF');
        }
      P.send_all(message, 1);
    }
}

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::private_input(
    unsigned int player, int target, unsigned int channel,
    Processor<SRegint, SBit> &Proc, Player &P,
    Machine<SRegint, SBit> &machine,
    offline_control_data &OCD,
    unsigned int vectorize,
    const vector<gfp> *values)
{

  Common_Subroutine_I(player, channel, vectorize, Proc, P, machine, OCD, values);

  if (player != P.whoami())
    {
      // Receive via Channel 1
      string ss;
      P.receive_from_player(player, ss, 1);
      check_length(ss.size(), rshares.size() * gfp::size());
      unsigned long pos= 0;
      gfp te;
      for (unsigned int i= 0; i < vectorize; i++)
        {
          pos+= te.input(ss, pos);
          Proc.get_Sp_ref(target + i).add(rshares[i], te, P.get_mac_keys());
        }
    }
  else
    {
      for (unsigned int i= 0; i < vectorize; i++)
        {
          Proc.get_Sp_ref(target + i).add(rshares[i], epsilon[i], P.get_mac_keys());
        }
    }
}

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::private_permutation(
    unsigned int player, int target, unsigned int n, unsigned int players,
    Processor<SRegint, SBit> &Proc, Player &P,
    Machine<SRegint, SBit> &machine,
    offline_control_data &OCD,
    unsigned int number)
{
  if (players == 0)
    {
      vector<Share> bits;
      take_shuffle(bits, n, Proc.get_thread_num(), P.whoami());
      if (bits.size() != number)
        {
          throw invalid_params();
        }
      for (unsigned int i= 0; i < number; i++)
        {
          Proc.get_Sp_ref(target + i)= bits[i];
        }
      return;
    }
  // The program can be compiled for another sharing than the one it runs with
  vector<int> givers(P.nplayers());
  for (unsigned int i= 0; i < givers.size() && i < 32; i++)
    {
      givers[i]= (players >> i) & 1;
    }
  const bool is_matrix= number == (unsigned long) n * n; // the network always has fewer switches
  if (player >= givers.size() || givers[player] == 0 || (!is_matrix && number != waksman_size(n)) ||
      !Share::SD.M.check_qualified(givers))
    {
      throw invalid_params();
    }

  vector<gfp> values(number);
  if (player == P.whoami())
    {
      PRNG G;
      G.ReSeed(Proc.get_thread_num());
      const vector<unsigned int> order= uniform_permutation(n, G);
      vector<uint8_t> bits(number);
      if (is_matrix)
        {
          for (unsigned int i= 0; i < n; i++)
            {
              bits[order[i] * n + i]= 1;
            }
        }
      else
        {
          bits= waksman_bits(order);
        }
      for (unsigned int i= 0; i < number; i++)
        {
          values[i].assign(int(bits[i]));
        }
      if (!is_matrix && fault("wrong_control_bit", P.whoami()))
        {
          values[0].assign(2);
        }
      if (is_matrix && n > 1)
        { // each of them passes two of the three checks: bits, sums of the rows, sums of the columns
          gfp one;
          one.assign_one();
          gfp *row= &values[order[0] * n], *other= &values[order[1] * n]; // (1, 0, ...) and (0, 1, ...)
          if (fault("wrong_matrix_entry", P.whoami()))
            {
              row[0].add(one);
              row[1].sub(one);
              other[0].sub(one);
              other[1].add(one);
            }
          if (fault("wrong_matrix_row", P.whoami()))
            {
              swap(row[0], other[0]);
            }
          if (fault("wrong_matrix_column", P.whoami()))
            {
              swap(row[0], row[1]);
            }
        }
    }
  private_input(player, target, 0, Proc, P, machine, OCD, number, &values);
}

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::reshare_permutation(
    unsigned int left_out, int target, int source, const gfp &number,
    unsigned int n, bool inverse,
    Processor<SRegint, SBit> &Proc, Player &P,
    unsigned int size)
{
  if (Share::SD.type != Shamir || Share::SD.threshold != 1 || P.nplayers() != 3 || left_out > 2 ||
      n == 0 || size % n != 0)
    {
      throw invalid_params();
    }
  const unsigned int me= P.whoami(), columns= size / n;
  vector<gfp> result(size);
  for (gfp &x : result)
    {
      x.assign_zero();
    }
  // Channel 1, as for private inputs
  auto add_from= [&](unsigned int player) {
    string message;
    P.receive_from_player(player, message, 1);
    check_length(message.size(), size * gfp::size());
    unsigned long pos= 0;
    gfp x;
    for (unsigned int i= 0; i < size; i++)
      {
        pos+= x.input(message, pos);
        result[i].add(x);
      }
  };

  if (me == left_out)
    {
      add_from(left_out == 0 ? 1 : 0);
      add_from(left_out == 2 ? 1 : 2);
    }
  else
    {
      const unsigned int other= 3 - me - left_out;
      string &key= pair_keys[left_out];
      if (key.empty())
        {
          if (me < other)
            {
              key.resize(SEED_SIZE);
              P.G.get_random_bytes((uint8_t *) &key[0], SEED_SIZE);
              P.send_to_player(other, key, 1);
            }
          else
            {
              P.receive_from_player(other, key, 1);
              check_length(key.size(), SEED_SIZE);
            }
        }
      stringstream seed;
      seed << key;
      number.output(seed, false);
      string seed_bytes= seed.str();
      PRNG G;
      G.SetSeed((unsigned char *) &seed_bytes[0], seed_bytes.size());
      const vector<unsigned int> order= uniform_permutation(n, G);
      vector<unsigned int> from(order);
      if (!inverse)
        {
          for (unsigned int i= 0; i < n; i++)
            {
              from[order[i]]= i;
            }
        }

      // The secret is the sum of one part of each of the two players. Both share their part again
      vector<int> rows(3, 1);
      rows[left_out]= 0;
      vector<gfp> weights;
      vector<vector<gfp>> all_shares;
      Share::SD.M.Make_Recon(weights, all_shares, rows);
      const gfp weight= weights[me < other ? 0 : 1];
      gfp one; // the error of the faults below
      one.assign_one();
      vector<Share> shares(3, Share(me));
      stringstream to_other, to_left_out;
      for (unsigned int i= 0; i < size; i++)
        {
          gfp part;
          part.mul(weight, Proc.get_Sp_ref(source + from[i / columns] * columns + i % columns).get_share(0));
          // wrong_reshare: a value in the first step of the player. The others: a tag, a value in the last step, one
          // while it moves back, and one that the same player takes away again in its next step
          const unsigned int source_place= from[i / columns] * columns + i % columns;
          if ((i == 0 && (fault("wrong_reshare", me) || (left_out == 2 && fault("late_wrong_reshare", me)) ||
                          (inverse && fault("wrong_reshare_back", me)) ||
                          (left_out == 0 && !inverse && fault("cancelled_reshare", me)))) ||
              (i == columns / 2 && fault("wrong_reshare_tag", me)))
            {
              part.add(one);
            }
          if (source_place == 0 && left_out == 1 && !inverse && fault("cancelled_reshare", me))
            {
              part.sub(one);
            }
          make_shares(shares, part, P.G);
          result[i].add(shares[me].get_share(0));
          shares[other].get_share(0).output(to_other, false);
          shares[left_out].get_share(0).output(to_left_out, false);
        }
      // One of the two reads first, so that they never wait for each other with full buffers
      if (me < other)
        {
          P.send_to_player(other, to_other.str(), 1);
          add_from(other);
        }
      else
        {
          add_from(other);
          P.send_to_player(other, to_other.str(), 1);
        }
      P.send_to_player(left_out, to_left_out.str(), 1);
    }

  Proc.increment_counters(size);
  for (unsigned int i= 0; i < size; i++)
    {
      Proc.get_Sp_ref(target + i).set_player_and_shares(me, {result[i]});
    }
}

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::mprivate_input(
    unsigned int player, int target, unsigned int channel,
    unsigned int n,
    Processor<SRegint, SBit> &Proc, Player &P,
    Machine<SRegint, SBit> &machine,
    offline_control_data &OCD,
    unsigned int vectorize)
{

  Common_Subroutine_I(player, channel, n * vectorize, Proc, P, machine, OCD);

  Share S;
  if (player != P.whoami())
    {
      // Receive via Channel 1
      string ss;
      P.receive_from_player(player, ss, 1);
      check_length(ss.size(), rshares.size() * gfp::size());
      unsigned long pos= 0;
      gfp te;
      unsigned int cnt= 0;
      for (unsigned int i= 0; i < vectorize; i++)
        {
          long reg= Proc.read_Ri(target + i);
          for (unsigned int j= 0; j < n; j++)
            {
              pos+= te.input(ss, pos);
              S.add(rshares[cnt], te, P.get_mac_keys());
              machine.Ms.write(reg + j, S, machine.verbose, Proc.get_PC());
              cnt++;
            }
        }
    }
  else
    {
      unsigned int cnt= 0;
      for (unsigned int i= 0; i < vectorize; i++)
        {
          long reg= Proc.read_Ri(target + i);
          for (unsigned int j= 0; j < n; j++)
            {
              S.add(rshares[cnt], epsilon[cnt], P.get_mac_keys());
              machine.Ms.write(reg + j, S, machine.verbose, Proc.get_PC());
              cnt++;
            }
        }
    }
}

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::Common_Subroutine_O(unsigned int player, unsigned int number,
                                                      Processor<SRegint, SBit> &Proc, Player &P,
                                                      offline_control_data &OCD)
{
  int thread= Proc.get_thread_num();
  Wait_For_Preproc(DATA_INPUT_MASK, number, thread, OCD, player);

  OCD.OCD_mutex[thread].lock();

  epsilon.resize(number);
  rshares.resize(number);

  if (player == P.whoami())
    {
      for (unsigned int i= 0; i < number; i++)
        {
          epsilon[i]= SacrificeD[thread].ID.opened_ios.front();
          SacrificeD[thread].ID.opened_ios.pop_front();
        }
    }

  for (unsigned int i= 0; i < number; i++)
    {
      rshares[i]= SacrificeD[thread].ID.ios[player].front();
      SacrificeD[thread].ID.ios[player].pop_front();
    }

  OCD.OCD_mutex[thread].unlock();
#ifdef BENCH_OFFLINE
  P.inputs+= number;
#endif
}

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::private_output(
    unsigned int player, int source, unsigned int channel,
    Processor<SRegint, SBit> &Proc, Player &P,
    Machine<SRegint, SBit> &machine,
    offline_control_data &OCD,
    unsigned int vectorize)
{
  Common_Subroutine_O(player, vectorize, Proc, P, OCD);

  for (unsigned int i= 0; i < vectorize; i++)
    {
      rshares[i].add(Proc.get_Sp_ref(source + i));
    }

  // Via Channel one to avoid conflicts with START/STOP Opens
  vector<gfp> values(vectorize);
  Proc.Open_To_All_Begin(values, rshares, P, 1);
  Proc.Open_To_All_End(values, rshares, P, 1);

  // Guaranteed to be in online thread zero
  Proc.RunOpenCheck(P, machine.get_IO().Get_Check(), 1);
  Proc.RunOpenCheck(P, machine.get_IO().Get_Check(), 2);
  if (player == P.whoami())
    {
      for (unsigned int i= 0; i < vectorize; i++)
        {
          values[i].sub(epsilon[i]);
          machine.get_IO().private_output_gfp(values[i], channel);
        }
    }
}

template<class SRegint, class SBit>
void Processor_IO<SRegint, SBit>::mprivate_output(
    unsigned int player, int source, unsigned int channel,
    unsigned int n,
    Processor<SRegint, SBit> &Proc, Player &P,
    Machine<SRegint, SBit> &machine,
    offline_control_data &OCD,
    unsigned int vectorize)
{
  Common_Subroutine_O(player, n * vectorize, Proc, P, OCD);

  unsigned int cnt= 0;
  for (unsigned int i= 0; i < vectorize; i++)
    {
      long reg= Proc.read_Ri(source + i);
      for (unsigned int j= 0; j < n; j++)
        {
          rshares[cnt].add(machine.Ms.read(reg + j, machine.verbose));
          cnt++;
        }
    }

  // Via Channel one to avoid conflicts with START/STOP Opens
  vector<gfp> values(n * vectorize);
  Proc.Open_To_All_Begin(values, rshares, P, 1);
  Proc.Open_To_All_End(values, rshares, P, 1);

  // Guaranteed to be in online thread zero
  Proc.RunOpenCheck(P, machine.get_IO().Get_Check(), 1);
  Proc.RunOpenCheck(P, machine.get_IO().Get_Check(), 2);
  if (player == P.whoami())
    {
      for (unsigned int i= 0; i < n * vectorize; i++)
        {
          values[i].sub(epsilon[i]);
          machine.get_IO().private_output_gfp(values[i], channel);
        }
    }
}

template class Processor_IO<aBitVector, aBit>;
template class Processor_IO<aBitVector2, Share2>;
