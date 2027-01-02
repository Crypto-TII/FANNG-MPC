/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/
#include "DPF.h"
#include "Shuffles.h"
#include "GC/Garbled.h"
#include "GC/Base_Circuits.h"
#include "OT/OT_Thread_Data.h"
#include "LSSS/Open_Protocol2.h"
#include "Material_Run.h"
#include "offline_phases.h"
#include "config.h"
#include "offline.h"
#include "offline_IO_production.h"
#include "offline_data.h"
#include "sacrifice.h"

#include "LSSS/PRSS.h"
#include "LSSS/PRZS.h"
#include "Tools/Fault.h"
#include "Tools/Timer.h"

#include <functional>
#include <mutex>
#include <unistd.h>
using namespace std;

extern Timer global_time;

extern vector<sacrificed_data> SacrificeD;
extern OT_Thread_Data OTD;
extern Base_Circuits Global_Circuit_Store;

enum ODtype {
  Triples,
  Squares,
  Bits
};

// Checks exit/wait, by player zero making decisions and conveying this
// to all others. This means players are in sync with player zero. Even
// if they know themselves they should die gracefully/wait
// Returns
//    0 = OK, prepare some more stuff
//    1 = Exit
//    2 = Wait
// The lists change in other threads, so even reading their sizes needs the locks
int check_exit(int num_online, const Player &P, offline_control_data &OCD, ODtype T)
{
  int result= 0;
  string ss= "-";
  if (P.whoami() == 0)
    {
      OCD.OCD_mutex[num_online].lock();
      if (OCD.finish_offline[num_online] == 1)
        {
          ss= "E";
          result= 1;
        }
      OCD.OCD_mutex[num_online].unlock();
      if (result == 0)
        { /* wait if the queues are too big */
          switch (T)
            {
              case Triples:
                OCD.mul_mutex[num_online].lock();
                if ((SacrificeD[num_online].TD.ta.size() > OCD.mx_triples_sacrifice) || (OCD.totm[num_online] > OCD.maxm && OCD.maxm != 0))
                  {
                    result= 2;
                    ss= "W";
                  }
                OCD.mul_mutex[num_online].unlock();
                break;
              case Squares:
                OCD.sqr_mutex[num_online].lock();
                if ((SacrificeD[num_online].SD.sa.size() > OCD.mx_squares_sacrifice) || (OCD.tots[num_online] > OCD.maxs && OCD.maxs != 0))
                  {
                    result= 2;
                    ss= "W";
                  }
                OCD.sqr_mutex[num_online].unlock();
                break;
              case Bits:
                OCD.bit_mutex[num_online].lock();
                if ((SacrificeD[num_online].BD.bb.size() > OCD.mx_bits_sacrifice) || (OCD.totb[num_online] > OCD.maxb && OCD.maxb != 0))
                  {
                    result= 2;
                    ss= "W";
                  }
                OCD.bit_mutex[num_online].unlock();
                break;
              default:
                throw bad_value();
            }
        }
      P.send_all(ss, 0);
    }
  else
    {
      P.receive_from_player(0, ss, 0);
      if (ss.compare("E") == 0)
        {
          result= 1;
        }
      if (ss.compare("W") == 0)
        {
          result= 2;
        }
    }
  return result;
}

void mult_phase(int num_online, Player &P, int fake_sacrifice,
                offline_control_data &OCD, const FHE_PK &pk,
                const FHE_SK &sk, const FFT_Data &PTD,
                FHE_Industry &industry,
                int verbose)
{
  // Initialize PRSS stuff
  PRSS prss(P);
  PRZS przs(P);
  FakePrep prep(P);

  list<Share> a, b, c;
  list<Share>::iterator it;
  int flag;
  while (0 == 0)
    {
      flag= check_exit(num_online, P, OCD, Triples);
      /* Needs to die gracefully if online is gone */
      if (flag == 1)
        {
          printf("Exiting mult phase : thread = %d\n", num_online);
          OCD.OCD_mutex[num_online].lock();
          OCD.finished_offline[num_online]++;
          OCD.OCD_mutex[num_online].unlock();
          return;
        }

      if (flag == 2)
        {
          nanosleep(&time_s, NULL);
        }
      else
        {
          if (verbose > 1)
            {
              printf("In triples: thread = %d\n", num_online);
              fflush(stdout);
            }

          offline_phase_triples(P, prss, przs, prep, a, b, c, pk, sk, PTD, fake_sacrifice, industry);
          P.OP->RunOpenCheck(P, "", 0);
          if (verbose > 1)
            {
              printf("Out of triples: thread = %d\n", num_online);
              fflush(stdout);
            }

          /* Add to queues */
          OCD.mul_mutex[num_online].lock();
          OCD.totm[num_online]+= a.size();
          it= SacrificeD[num_online].TD.ta.end();
          SacrificeD[num_online].TD.ta.splice(it, a);
          it= SacrificeD[num_online].TD.tb.end();
          SacrificeD[num_online].TD.tb.splice(it, b);
          it= SacrificeD[num_online].TD.tc.end();
          SacrificeD[num_online].TD.tc.splice(it, c);
          OCD.mul_mutex[num_online].unlock();
        }
    }
}

void square_phase(int num_online, Player &P, int fake_sacrifice,
                  offline_control_data &OCD,
                  const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
                  FHE_Industry &industry,
                  int verbose)
{
  // Initialize PRSS stuff
  PRSS prss(P);
  PRZS przs(P);
  FakePrep prep(P);

  list<Share> a, b, c;
  list<Share>::iterator it;
  int flag;
  while (0 == 0)
    {
      flag= check_exit(num_online, P, OCD, Squares);

      /* Needs to die gracefully if online is gone */
      if (flag == 1)
        {
          printf("Exiting square phase: thread = %d\n", num_online);
          OCD.OCD_mutex[num_online].lock();
          OCD.finished_offline[num_online]++;
          OCD.OCD_mutex[num_online].unlock();
          return;
        }

      if (flag == 2)
        {
          nanosleep(&time_s, NULL);
        }
      else
        {
          if (verbose > 1)
            {
              printf("In squares: thread = %d\n", num_online);
              fflush(stdout);
            }

          offline_phase_squares(P, prss, przs, prep, a, b, pk, sk, PTD, fake_sacrifice, industry);
          P.OP->RunOpenCheck(P, "", 0);
          if (verbose > 1)
            {
              printf("Out of squares: thread = %d\n", num_online);
              fflush(stdout);
            }

          /* Add to queues */
          OCD.sqr_mutex[num_online].lock();
          OCD.tots[num_online]+= a.size();
          it= SacrificeD[num_online].SD.sa.end();
          SacrificeD[num_online].SD.sa.splice(it, a);
          it= SacrificeD[num_online].SD.sb.end();
          SacrificeD[num_online].SD.sb.splice(it, b);
          OCD.sqr_mutex[num_online].unlock();
        }
    }
}

void bit_phase(int num_online, Player &P, int fake_sacrifice,
               offline_control_data &OCD,
               const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
               FHE_Industry &industry,
               int verbose)
{
  // Initialize PRSS stuff
  PRSS prss(P);
  PRZS przs(P);
  FakePrep prep(P);

  list<Share> a, b, c;
  list<Share>::iterator it;
  int flag;
  while (0 == 0)
    {
      flag= check_exit(num_online, P, OCD, Bits);

      /* Needs to die gracefully if online is gone */
      if (flag == 1)
        {
          printf("Exiting bit phase: thread = %d\n", num_online);
          OCD.OCD_mutex[num_online].lock();
          OCD.finished_offline[num_online]++;
          OCD.OCD_mutex[num_online].unlock();
          return;
        }

      if (flag == 2)
        {
          nanosleep(&time_s, NULL);
        }
      else
        {
          if (verbose > 1)
            {
              printf("In bits: thread = %d\n", num_online);
              fflush(stdout);
            }

          offline_phase_bits(P, prss, przs, prep, b, pk, sk, PTD, fake_sacrifice, industry);
          P.OP->RunOpenCheck(P, "", 0);

          if (verbose > 1)
            {
              printf("Out of bits: thread = %d\n", num_online);
              fflush(stdout);
            }

          /* Add to queues */
          OCD.bit_mutex[num_online].lock();
          OCD.totb[num_online]+= b.size();
          it= SacrificeD[num_online].BD.bb.end();
          SacrificeD[num_online].BD.bb.splice(it, b);
          OCD.bit_mutex[num_online].unlock();
        }
    }
}

/* Decide what to do for the inputs thread
 *   Make inputs or exit or wait
 * All players propose and then they take the minumum
 */
bool propose_what_to_do(int num_online, Player &P, int &finish,
                        vector<int> &make_inputs, bool &minput_global,
                        offline_control_data &OCD,
                        int verbose)
{
  // The number of sacrifice equations we need per item produced
  int rep= sacrifice_stat_sec / numBits(gfp::pr()) + 1;

  // Each player first either proposes a set of numbers or an exit
  finish= 0;
  minput_global= false;
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      make_inputs[i]= 0;
    }

  OCD.OCD_mutex[num_online].lock();
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if ((OCD.maxI == 0 && SacrificeD[num_online].ID.ios[i].size() < OCD.mx_IO_sacrifice) || (OCD.totI[num_online] < OCD.maxI))
        {
          make_inputs[i]= 1;
          minput_global= true;
        }
    }

  /* Needs to die gracefully if we are told to */
  // If I am exiting tell other players
  if (OCD.finish_offline[num_online] == 1)
    {
      finish= -1;
    }
  OCD.OCD_mutex[num_online].unlock();

  // Propose to other players what I have
  stringstream ss;
  ss << (fault("bad_finish_proposal", P.whoami()) ? -2 : finish) << " ";
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      ss << (fault("bad_input_proposal", P.whoami()) ? 2 : make_inputs[i]) << " ";
    }
  if (verbose > 1)
    {
      printf("Proposing Sacrifice : thread = %d : %s rep=%d\n", num_online,
             ss.str().c_str(), rep);
      fflush(stdout);
    }
  P.send_all(ss.str(), 0);

  // Now get data from all players taking minimum/max where necessary
  for (unsigned int i= 0; i < P.nplayers(); i++)
    {
      if (i != P.whoami())
        {
          string other;
          P.receive_from_player(i, other, 0);
          istringstream is(other);
          int fint, ni;
          is >> fint;
          if (is.fail() || fint < -1 || fint > 0)
            {
              throw bad_value();
            }
          finish= min(finish, fint);
          for (unsigned int j= 0; j < P.nplayers(); j++)
            {
              is >> ni;
              if (is.fail() || ni < 0 || ni > 1)
                {
                  throw bad_value();
                }
              make_inputs[j]= max(make_inputs[j], ni);
              if (make_inputs[j] == 1)
                {
                  minput_global= true;
                }
            }
        }
    }

  bool exit= false;
  // Signal exit if anyone signalled exit
  if (finish == -1)
    {
      exit= true;
    }
  return exit;
}

void inputs_phase(int num_online, Player &P, int fake_sacrifice,
                  offline_control_data &OCD, const FHE_PK &pk,
                  const FHE_SK &sk, const FFT_Data &PTD,
                  FHE_Industry &industry,
                  int verbose)
{
  int finish;

  // Initialize PRSS stuff for IO production
  PRSS prss(P);

  list<Share> a;
  list<gfp> opened;
  list<Share>::iterator it;
  list<gfp>::iterator it_g;
  vector<int> minputs(P.nplayers());
  bool minput_global, exit= false;
  while (0 == 0)
    {
      exit= propose_what_to_do(num_online, P, finish, minputs, minput_global, OCD,
                               verbose - 1);

      if (exit != true && finish == 0 && minput_global == false)
        {
          nanosleep(&time_s, NULL);
        }
      else
        {
          for (unsigned int i= 0; i < P.nplayers() && !exit; i++)
            {
              if (minputs[i])
                {
                  make_IO_data(P, fake_sacrifice, prss, i, a, opened, pk, sk, PTD, OCD, num_online, industry);

                  /* Add to queues */
                  OCD.OCD_mutex[num_online].lock();
                  OCD.totI[num_online]+= a.size();
                  it= SacrificeD[num_online].ID.ios[i].end();
                  SacrificeD[num_online].ID.ios[i].splice(it, a);
                  if (i == P.whoami())
                    {
                      it_g= SacrificeD[num_online].ID.opened_ios.end();
                      SacrificeD[num_online].ID.opened_ios.splice(it_g, opened);
                    }
                  OCD.OCD_mutex[num_online].unlock();
                }
            }
        }
      if (verbose > 0)
        { // Other threads change the queues and the totals meanwhile: read each under its lock
          auto locked= [](mutex &m, const function<double()> &read) {
            lock_guard<mutex> guard(m);
            return read();
          };

          // Print this data it is useful for debugging stuff
          const auto &S= SacrificeD[num_online];
          printf("Sacrifice Queues : thread = %d : %.0f %.0f %.0f : ", num_online,
                 locked(OCD.mul_mutex[num_online], [&]() { return S.TD.ta.size(); }),
                 locked(OCD.sqr_mutex[num_online], [&]() { return S.SD.sa.size(); }),
                 locked(OCD.bit_mutex[num_online], [&]() { return S.BD.bb.size(); }));
          for (unsigned int i= 0; i < P.nplayers(); i++)
            {
              printf("%.0f ", locked(OCD.OCD_mutex[num_online], [&]() { return S.ID.ios[i].size(); }));
            }
          printf("\n");
          fflush(stdout);

          // Printing timing information (good for timing offline phase)
          double total= 0, btotal= 0, avg;
          double time= global_time.elapsed();
          for (unsigned int i= 0; i < SacrificeD.size(); i++)
            {
              total+= locked(OCD.mul_mutex[i], [&]() { return OCD.totm[i]; });
            }
          btotal= total;
          avg= time / total;
          printf("Seconds per Mult Triple (all threads) %f : Total %f : Throughput %f\n", avg, total, 1 / avg);

          total= 0;
          for (unsigned int i= 0; i < SacrificeD.size(); i++)
            {
              total+= locked(OCD.sqr_mutex[i], [&]() { return OCD.tots[i]; });
            }
          btotal+= total;
          avg= time / total;
          printf("Seconds per Square Pair (all threads) %f : Total %f : Throughput %f\n", avg, total, 1 / avg);

          total= 0;
          for (unsigned int i= 0; i < SacrificeD.size(); i++)
            {
              total+= locked(OCD.bit_mutex[i], [&]() { return OCD.totb[i]; });
            }
          btotal+= total;
          avg= time / total;
          printf("Seconds per Bit (all threads) %f : Total %f : Throughput %f\n", avg, total, 1 / avg);
          avg= time / btotal;
          printf("Seconds per `Thing` (all threads) %f : Total %f : Throughput %f\n", avg, total, 1 / avg);
        }
      if (!exit && (OCD.maxm != 0 || OCD.maxs != 0 || OCD.maxb != 0 || OCD.maxI != 0))
        { /* Check whether we should kill the offline phase as we have now enough data */
          exit= true;

          OCD.mul_mutex[num_online].lock();
          if (OCD.totm[num_online] < OCD.maxm || OCD.maxm == 0)
            {
              exit= false;
            }
          OCD.mul_mutex[num_online].unlock();

          OCD.sqr_mutex[num_online].lock();
          if (OCD.tots[num_online] < OCD.maxs || OCD.maxs == 0)
            {
              exit= false;
            }
          OCD.sqr_mutex[num_online].unlock();

          OCD.bit_mutex[num_online].lock();
          if (OCD.totb[num_online] < OCD.maxb || OCD.maxb == 0)
            {
              exit= false;
            }
          OCD.bit_mutex[num_online].unlock();

          OCD.OCD_mutex[num_online].lock();
          if (OCD.totI[num_online] < OCD.maxI || OCD.maxI == 0)
            {
              exit= false;
            }
          OCD.OCD_mutex[num_online].unlock();

          if (exit)
            {
              OCD.OCD_mutex[num_online].lock();
              OCD.finish_offline[num_online]= 1;
              OCD.OCD_mutex[num_online].unlock();
              printf("We have enough data to stop offline phase now\n");
            }
        }
      if (exit)
        {
          OCD.OCD_mutex[num_online].lock();
          OCD.finished_offline[num_online]++;
          OCD.OCD_mutex[num_online].unlock();
        }
      if (exit)
        {
          printf("Exiting inputs phase : thread = %d\n", num_online);
          return;
        }
    }
}

void make_and_store(int kind, int thread, Player &P, int fake_sacrifice,
                    offline_control_data &OCD,
                    const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
                    FHE_Industry &industry)
{
  PRSS prss(P);
  PRZS przs(P);
  FakePrep prep(P);
  list<Share> a, b, c;
  const unsigned int amount= material_run.amounts[kind];
  if (kind == 3)
    {
      for (unsigned int owner= 0; owner < P.nplayers(); owner++)
        {
          for (unsigned int made= 0; made < amount;)
            {
              list<gfp> clear;
              make_IO_data(P, fake_sacrifice, prss, owner, a, clear, pk, sk, PTD, OCD, thread, industry);
              made+= a.size();
              OCD.totI[thread]+= a.size();
              material_run.put_masks(thread, owner, a, clear);
            }
        }
    }
  else
    {
      for (unsigned int made= 0; made < amount;)
        {
          if (kind == 0)
            {
              offline_phase_triples(P, prss, przs, prep, a, b, c, pk, sk, PTD, fake_sacrifice, industry);
              P.OP->RunOpenCheck(P, "", 0);
              made+= a.size();
              OCD.totm[thread]+= a.size();
              material_run.put_triples(thread, a, b, c);
            }
          else if (kind == 1)
            {
              offline_phase_squares(P, prss, przs, prep, a, b, pk, sk, PTD, fake_sacrifice, industry);
              P.OP->RunOpenCheck(P, "", 0);
              made+= a.size();
              OCD.tots[thread]+= a.size();
              material_run.put_squares(thread, a, b);
            }
          else
            {
              offline_phase_bits(P, prss, przs, prep, b, pk, sk, PTD, fake_sacrifice, industry);
              P.OP->RunOpenCheck(P, "", 0);
              made+= b.size();
              OCD.totb[thread]+= b.size();
              material_run.put_bits(thread, b);
            }
        }
    }
  // The FHE factories stop when all four kinds are done
  lock_guard<mutex> guard(OCD.OCD_mutex[thread]);
  OCD.finished_offline[thread]++;
}

// Shared bits, AND triples and garbled circuits. The OT threads check the bits and triples before they give them out
static void make_and_store_OT(int thread, Player &P)
{
  const unsigned int step= 32768;
  for (unsigned int made= 0; made < material_run.amounts[6]; made+= step)
    {
      list<aBit> b= OTD.aBD.get_aShares(thread, step);
      material_run.put_aBits(thread, b);
    }
  for (unsigned int made= 0; made < material_run.amounts[7]; made+= step)
    {
      list<aTriple> t= OTD.aAD.get_aANDs(thread, step);
      material_run.put_aANDs(thread, t);
    }
  for (const auto &c : material_run.circuits)
    {
      const Circuit &C= Global_Circuit_Store.get(c.first);
      const size_t size= Base_Garbled_Circuit::size(C, P.nplayers());
      Material_Block block= {0, ""};
      for (unsigned int i= 0; i < c.second; i++)
        {
          Base_Garbled_Circuit GC;
          GC.Garble(C, P, thread);
          P.Check_Broadcast(2); // all players have the same table; otherwise only the evaluation checks it
          block.data+= GC.output();
          block.items++;
          if (block.data.size() + size > circuits_block_size || i + 1 == c.second)
            {
              material_run.put_circuits(thread, c.first, block);
              block= {0, ""};
            }
        }
    }
}

template<class SBit>
void make_and_store_bits(int thread, Player &P, int fake_sacrifice,
                           offline_control_data &OCD, MaliciousDABitMachine<SBit> &machine,
                           const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
                           FHE_Industry &industry)
{
  PRSS prss(P);
  PRZS przs(P);
  FakePrep prep(P);
  sacrificed_data &S= SacrificeD[thread];
  make_more= [&](int type, unsigned int player) {
    list<Share> a, b, c;
    list<gfp> clear;
    switch (type)
      {
        case DATA_TRIPLE:
          offline_phase_triples(P, prss, przs, prep, a, b, c, pk, sk, PTD, fake_sacrifice, industry);
          P.OP->RunOpenCheck(P, "", 0);
          S.TD.ta.splice(S.TD.ta.end(), a);
          S.TD.tb.splice(S.TD.tb.end(), b);
          S.TD.tc.splice(S.TD.tc.end(), c);
          break;
        case DATA_BIT:
          offline_phase_bits(P, prss, przs, prep, b, pk, sk, PTD, fake_sacrifice, industry);
          P.OP->RunOpenCheck(P, "", 0);
          S.BD.bb.splice(S.BD.bb.end(), b);
          break;
        case DATA_INPUT_MASK:
          make_IO_data(P, fake_sacrifice, prss, player, a, clear, pk, sk, PTD, OCD, thread, industry);
          S.ID.ios[player].splice(S.ID.ios[player].end(), a);
          if (player == P.whoami())
            {
              S.ID.opened_ios.splice(S.ID.opened_ios.end(), clear);
            }
          break;
        default:
          throw bad_value();
      }
  };
  if (Share::SD.Etype == HSS && material_run.wants_bits())
    { // the key of the shared bits is set just before this flag
      for (bool wait= true; wait;)
        {
          nanosleep(&time_s, NULL);
          lock_guard<mutex> guard(OTD.aBD.aBD_mutex);
          wait= !OTD.ready;
        }
    }
  if (material_run.wants_bits())
    {
      unique_ptr<AbstractDABitGenerator<SBit>> generator(machine.new_generator(P, thread));
      daBitVector<SBit> daBits;
      for (unsigned int made= 0; made < material_run.amounts[5];)
        {
          made+= daBits.make_and_store(*generator, P);
        }
      if (Share::SD.Etype == HSS)
        {
          make_and_store_OT(thread, P);
        }
    }
  make_and_store_dpfs(thread, P, OCD);
  make_and_store_shuffles(thread, P, OCD);
  // Every opened value, also on the other connections, is checked before the batch can be used
  for (int connection : {0, 2})
    {
      P.OP->RunOpenCheck(P, "", connection);
      P.OP2->RunOpenCheck(P, "", connection);
    }
  make_more= nullptr; // it refers to this function's data
  // The FHE factories and the OT threads can stop
  lock_guard<mutex> guard(OCD.OCD_mutex[thread]);
  OCD.finished_offline[thread]++;
  OCD.finish_offline[thread]= 1;
  OCD.finished_online[thread]= 1;
}

template void make_and_store_bits(int thread, Player &P, int fake_sacrifice, offline_control_data &OCD,
                                    MaliciousDABitMachine<aBit> &machine, const FHE_PK &pk, const FHE_SK &sk,
                                    const FFT_Data &PTD, FHE_Industry &industry);
template void make_and_store_bits(int thread, Player &P, int fake_sacrifice, offline_control_data &OCD,
                                    MaliciousDABitMachine<Share2> &machine, const FHE_PK &pk, const FHE_SK &sk,
                                    const FFT_Data &PTD, FHE_Industry &industry);
