/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include <fcntl.h>
#include <fstream>
using namespace std;

#include "Machine.h"

#include "LSSS/Share.h"
#include "Mod2Engine/aBitVector2.h"
#include "OT/aBitVector.h"
#include "Offline/Material_Run.h"

// On sets with MACs the memory file ends with this and the identity of the encrypted MAC keys
static const string memory_mark= "MAC keys ";

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::SetUp_Memory(unsigned int whoami, const string &memtype)
{
  char filename[2048];

  Mc.set_default(gfp(0));
  Ms.set_default(Share(whoami));
  Mr.set_default(Integer(0));
  Msr.set_default(SRegint(0));

  Mc.initialize(verbose);
  Ms.initialize(verbose);
  Mr.initialize(verbose);
  Msr.initialize(verbose);

  // Initialize the global memory
  if (memtype.compare("old") == 0)
    {
      sprintf(filename, "Data/Memory-P%d", whoami);
      ifstream inpf(filename, ios::in | ios::binary);
      if (inpf.fail())
        {
          throw file_error(filename);
        }
      // See below for ordering here
      inpf >> Mc >> Mr >> Ms;
      string mark;
      getline(inpf, mark);
      if (mark.find(memory_mark) == 0)
        {
          material_run.memory_keys= mark.substr(memory_mark.size()); // compared before the run opens anything
        }
      inpf.close();
    }
  else if (!(memtype.compare("empty") == 0))
    {
      cerr << "Invalid memory argument" << endl;
      exit(1);
    }
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Dump_Memory(unsigned int whoami)
{
  // Write out the memory to use next time
  char filename[2048];
  sprintf(filename, "Data/Memory-P%d", whoami);
  // Written to a new file that takes the place of the old one when it is complete. Not as one string: it can be large
  const string new_file= string(filename) + ".new";
  write_synced(new_file, "", O_TRUNC); // readable by this user only
  ofstream outf(new_file, ios::out | ios::binary);
  if (outf.fail())
    {
      throw file_error(filename);
    }
  // We do it in this order as this is needed by Script/test_result.py
  // and we do not want that Script to worry about sizes of Shares
  outf << Mc << Mr << Ms;
  if (Share::SD.nmacs > 0)
    {
      outf << memory_mark << material_run.keys.mac_id() << "\n";
    }
  outf.close();
  if (outf.fail())
    {
      throw file_error(new_file);
    }
  rename_synced(filename);
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Load_Schedule_Into_Memory()
{
  unsigned int nprogs= schedule.progs.size();

  // Load in the programs
  progs.resize(nprogs);
  for (unsigned int i= 0; i < nprogs; i++)
    {
      progs[i].parse(schedule.progs[i]);
    }
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Init_OTI(unsigned int nthreads)
{
  for (unsigned int i= 0; i < nthreads; i++)
    {
      pthread_mutex_init(&online_mutex[i], NULL);
      if (pthread_cond_init(&machine_ready[i], NULL) != 0)
        {
          throw thread_error("cond_init: machine_ready");
        }
      if (pthread_cond_init(&online_thread_ready[i], NULL) != 0)
        {
          throw thread_error("cond_init: thread_ready");
        }
      OTI[i].prognum= -2; // Dont do anything until we are ready
      OTI[i].finished= true;
      OTI[i].ready= false;
      OTI[i].arg= 0;
      OTI[i].pc= 0;
      // lock online thread for synchronization
      pthread_mutex_lock(&online_mutex[i]);
    }
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::SetUp_Threads(unsigned int nthreads)
{
  // Set up the thread data
  OTI.resize(nthreads);
  online_mutex.resize(nthreads);
  online_thread_ready.resize(nthreads);
  machine_ready.resize(nthreads);
  schedule.set_max_n_threads(nthreads);

  Init_OTI(nthreads);
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Synchronize()
{
  for (unsigned int i= 0; i < OTI.size(); i++)
    {
      while (!OTI[i].ready)
        {
          fprintf(stderr, "Waiting for thread %d to be ready\n", i);
          if (pthread_cond_wait(&online_thread_ready[i], &online_mutex[i]) != 0)
            {
              throw thread_error("cond_wait: thread_ready");
            }
        }
      pthread_mutex_unlock(&online_mutex[i]);
    }
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Signal_Ready(unsigned int num, bool flag)
{
  pthread_mutex_lock(&online_mutex[num]);
  OTI[num].ready= flag;
  if (flag)
    {
      if (pthread_cond_signal(&online_thread_ready[num]) != 0)
        {
          throw thread_error("cond_signal: thread_ready");
        }
    }
  else
    {
      OTI[num].prognum= -1;
      if (pthread_cond_signal(&machine_ready[num]) != 0)
        {
          throw thread_error("cond_signal: machine_ready");
        }
    }
  pthread_mutex_unlock(&online_mutex[num]);
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Lock_Until_Ready(unsigned int num)
{
  pthread_mutex_lock(&online_mutex[num]);
  while (!OTI[num].ready) // a wait can wake without a signal, or on another signal of this condition
    {
      if (pthread_cond_wait(&machine_ready[num], &online_mutex[num]) != 0)
        {
          throw thread_error("cond_wait: machine_ready");
        }
    }
  pthread_mutex_unlock(&online_mutex[num]);
}

template<class SRegint, class SBit>
int Machine<SRegint, SBit>::Pause_While_Nothing_To_Do(unsigned int num)
{
  pthread_mutex_lock(&online_mutex[num]);
  while (OTI[num].prognum == -2)
    {
      if (pthread_cond_wait(&machine_ready[num], &online_mutex[num]) != 0)
        {
          throw thread_error("cond_wait: machine_ready");
        }
    }
  int program= OTI[num].prognum;
  OTI[num].prognum= -2; // Reset it to run nothing next
  pthread_mutex_unlock(&online_mutex[num]);
  return program;
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Signal_Finished_Tape(unsigned int num)
{
  pthread_mutex_lock(&online_mutex[num]);
  OTI[num].finished= true;
  if (pthread_cond_signal(&online_thread_ready[num]) != 0)
    {
      throw thread_error("cond_signal: thread_ready");
    }
  pthread_mutex_unlock(&online_mutex[num]);
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::Lock_Until_Finished_Tape(unsigned int num)
{
  pthread_mutex_lock(&online_mutex[num]);
  while (!OTI[num].finished) // online_thread_ready is also signalled by Signal_Ready
    {
      if (pthread_cond_wait(&online_thread_ready[num], &online_mutex[num]) != 0)
        {
          throw thread_error("cond_wait: thread_ready");
        }
    }
  pthread_mutex_unlock(&online_mutex[num]);
}

// This runs tape tape_number on thread thread_number with argument arg
template<class SRegint, class SBit>
void Machine<SRegint, SBit>::run_tape(unsigned int thread_number,
                                      unsigned int tape_number,
                                      int arg,
                                      unsigned int pc)
{
  if (thread_number >= OTI.size())
    {
      throw Processor_Error("invalid thread number: " + to_string(thread_number) +
                            "/" + to_string(OTI.size()));
    }
  if (tape_number >= progs.size())
    {
      throw Processor_Error("invalid tape number: " + to_string(tape_number) +
                            "/" + to_string(progs.size()));
    }

  pthread_mutex_lock(&online_mutex[thread_number]);
  OTI[thread_number].prognum= tape_number;
  OTI[thread_number].arg= arg;
  OTI[thread_number].pc= pc;
  OTI[thread_number].finished= false;
  if (pthread_cond_signal(&machine_ready[thread_number]) != 0)
    {
      throw thread_error("cond_signal: machine_ready");
    }
  pthread_mutex_unlock(&online_mutex[thread_number]);
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::run()
{
  // Initialise the timers
  timers.resize(N_TIMERS);
  for (unsigned int i= 0; i < N_TIMERS; i++)
    {
      timers[i].start();
    }

  // First go through the schedule and execute what is there
  bool flag= true;
  while (flag)
    {
      // First check if reached end of Schedule file..
      if (schedule.line_number == schedule.Sch.size())
        {
          flag= false;
        }
      else
        {
          unsigned int threads_on_line= schedule.Sch[schedule.line_number].size();
          for (unsigned int i= 0; i < threads_on_line; i++)
            { // Now load up data
              unsigned int tape_number= schedule.Sch[schedule.line_number][i][0];
              int arg= schedule.Sch[schedule.line_number][i][1];

              // cerr << "Run scheduled tape " << tn << " in thread " << i << endl;
              run_tape(i, tape_number, arg);
            }
          schedule.line_number++;
          // Make sure all terminate before we continue
          for (unsigned int i= 0; i < threads_on_line; i++)
            {
              Lock_Until_Finished_Tape(i);
            }
        }
    }

  // Now we have finished the schedule file output what we have done

  // What program did we run?
  if (schedule.compiler_command[0] != 0)
    {
      cerr << "Compiler: " << schedule.compiler_command << endl;
    }

  // Tell all online threads to stop
  for (unsigned int i= 0; i < OTI.size(); i++)
    {
      Signal_Ready(i, false);
    }

  cerr << "Waiting for all clients to finish" << endl;
  // Wait until all clients have signed out
  for (unsigned int i= 0; i < OTI.size(); i++)
    {
      pthread_mutex_lock(&online_mutex[i]);
      OTI[i].ready= true;
      if (pthread_cond_signal(&machine_ready[i]) != 0)
        {
          throw thread_error("cond_signal: machine_ready");
        }
      pthread_mutex_unlock(&online_mutex[i]);
    }
  threads_released= true;
  // The online threads still wake on these and take the mutex: they are destroyed in ~Machine,
  // after Run_Scale has joined the threads.
}

template<class SRegint, class SBit>
Machine<SRegint, SBit>::~Machine()
{
  if (!threads_released) // an error stopped run(): threads may still wait, and destroying would block
    return;
  for (unsigned int i= 0; i < online_mutex.size(); i++)
    {
      pthread_mutex_destroy(&online_mutex[i]);
      pthread_cond_destroy(&online_thread_ready[i]);
      pthread_cond_destroy(&machine_ready[i]);
    }
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::start_timer(unsigned int i)
{
  if (i >= N_TIMERS)
    {
      throw invalid_length();
    }
  timers[i].reset();
}

template<class SRegint, class SBit>
void Machine<SRegint, SBit>::stop_timer(unsigned int i)
{
  if (i >= N_TIMERS)
    {
      throw invalid_length();
    }
  double time= timers[i].elapsed();
  printf(BENCH_TEXT_BOLD BENCH_COLOR_GREEN BENCH_MAGIC_START
         "{\"timer\":%u,\n"
         "  \"time\":{\"seconds\":%lf,\"ms\":%.4lf}\n"
         "}\n" BENCH_MAGIC_END BENCH_ATTR_RESET,
         i, time, (time * 1000));
}

template class Machine<aBitVector, aBit>;
template class Machine<aBitVector2, Share2>;
