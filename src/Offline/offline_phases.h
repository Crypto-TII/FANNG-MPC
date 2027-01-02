/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/
#ifndef _offline_phases
#define _offline_phases

#include "DABitMachine.h"
#include "FHE_Factory.h"
#include "System/Player.h"
#include "offline_data.h"

void mult_phase(int num_online, Player &P, int fake_sacrifice,
                offline_control_data &OCD,
                const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
                FHE_Industry &industry,
                int verbose);

void square_phase(int num_online, Player &P, int fake_sacrifice,
                  offline_control_data &OCD,
                  const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
                  FHE_Industry &industry,
                  int verbose);

void bit_phase(int num_online, Player &P, int fake_sacrifice,
               offline_control_data &OCD,
               const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
               FHE_Industry &industry,
               int verbose);

/* Offline run only: makes a fixed amount and stores it. Every player has the same amounts, so
 * they stay in step without telling each other when to stop.
 *   kind: 0 triples, 1 squares, 2 bits, 3 input masks
 */
void make_and_store(int kind, int thread, Player &P, int fake_sacrifice,
                    offline_control_data &OCD,
                    const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
                    FHE_Industry &industry);

/* Offline run only: makes daBits and, on sets with OT, shared bits, AND triples and garbled circuits, and stores them. The triples, bits and masks that go into them
 * are made here too, apart from the stored ones, so none is used twice.
 */
template<class SBit>
void make_and_store_bits(int thread, Player &P, int fake_sacrifice,
                           offline_control_data &OCD, MaliciousDABitMachine<SBit> &machine,
                           const FHE_PK &pk, const FHE_SK &sk, const FFT_Data &PTD,
                           FHE_Industry &industry);

/* As well as doing the input generation, this also acts as a bit
 * of a control to ensure things close down cleanly
 */
void inputs_phase(int num_online, Player &P, int fake_sacrifice,
                  offline_control_data &OCD, const FHE_PK &pk,
                  const FHE_SK &sk, const FFT_Data &PTD,
                  FHE_Industry &industry,
                  int verbose);

#endif
