/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.



 * offline_data.cpp
 *
 *  Created on: Mar 10, 2019
 *      Author: dragos
 */

#include "offline_data.h"
#include "Material_Run.h"
#include "Material_Use.h"
#include "Processor/Instruction.h"
#include <unistd.h>

extern vector<sacrificed_data> SacrificeD;

thread_local function<void(int type, unsigned int player)> make_more;

/* Online run: take stored blocks until the queue holds enough. Offline run: make them.
 * In both, only one thread uses the queues, so they need no lock here.
 */
static void Fill_Queue(int type, unsigned int size, int thread, unsigned int player)
{
  sacrificed_data &S= SacrificeD[thread];
  const bool online= material_run.mode == Run_Mode::online;
  switch (type)
    {
      case DATA_TRIPLE:
        while (S.TD.ta.size() < size)
          {
            online ? material_run.take_triples(thread, S.TD.ta, S.TD.tb, S.TD.tc) : make_more(type, player);
          }
        break;
      case DATA_SQUARE:
        while (S.SD.sa.size() < size)
          {
            online ? material_run.take_squares(thread, S.SD.sa, S.SD.sb) : make_more(type, player);
          }
        break;
      case DATA_BIT:
      case DATA_SRAND:
        while (S.BD.bb.size() < size)
          {
            online ? material_run.take_bits(thread, S.BD.bb) : make_more(type, player);
          }
        break;
      case DATA_INPUT_MASK:
        while (S.ID.ios[player].size() < size)
          {
            online ? material_run.take_masks(thread, player, S.ID.ios[player], S.ID.opened_ios) : make_more(type, player);
          }
        break;
    }
}

void Wait_For_Preproc(int type, unsigned int size, int thread,
                      offline_control_data &OCD, unsigned int player)
{
  switch (type)
    {
      case DATA_TRIPLE:
        material_use.count(MATERIAL_TRIPLE, 0, size);
        break;
      case DATA_SQUARE:
        material_use.count(MATERIAL_SQUARE, 0, size);
        break;
      case DATA_BIT:
      case DATA_SRAND:
        material_use.count(MATERIAL_BIT, 0, size);
        break;
      case DATA_INPUT_MASK:
        material_use.count(MATERIAL_MASK, player, size);
        break;
    }
  if (material_run.mode != Run_Mode::all)
    {
      Fill_Queue(type, size, thread, player);
      return;
    }

  // Check to see if we have to wait
  bool wait= true;
  while (wait)
    {
      wait= false;
      switch (type)
        {
          case DATA_OTRIPLE:
          case DATA_TRIPLE:
            OCD.mul_mutex[thread].lock();
            if (SacrificeD[thread].TD.ta.size() < size)
              {
                wait= true;
              }
            OCD.mul_mutex[thread].unlock();
            break;
          case DATA_SQUARE:
            OCD.sqr_mutex[thread].lock();
            if (SacrificeD[thread].SD.sa.size() < size)
              {
                wait= true;
              }
            OCD.sqr_mutex[thread].unlock();
            break;
          case DATA_BIT:
          case DATA_OSRAND:
          case DATA_SRAND:
            OCD.bit_mutex[thread].lock();
            if (SacrificeD[thread].BD.bb.size() < size)
              {
                wait= true;
              }
            OCD.bit_mutex[thread].unlock();
            break;
          case DATA_INPUT_MASK:
            OCD.OCD_mutex[thread].lock();
            if (SacrificeD[thread].ID.ios[player].size() < size)
              {
                wait= true;
              }
            OCD.OCD_mutex[thread].unlock();
            break;
        }
      if (wait)
        {
          //cout << "Waiting to produce " << size << " values of type " << (int) type << endl;
          nanosleep(&time_s, NULL);
        }
    }
}
