/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/
#ifndef _Open_Protocol
#define _Open_Protocol

/* This class manages the opening of shares
 * We have two types of opening.
 *    - OpenToAll
 *    - OpenToOne
 *
 * For SPDZ OpenToAll uses the MAC_Check to
 * ensure all is OK.
 *
 * For Q2 access structures OpenToAll uses
 * a restricted network and then reconstructs
 * and hashes the result (to be checked later).
 *
 * OpenToOne for SPDZ does just the naive sending
 * of shares. Only for use in the offline phase really
 *
 * OpenToOne for Q2 access structures sends all
 * the shares in, and then uses the parity check
 * matrix to ensure all is OK
 */

#include "Share.h"
#include "Tools/buffer.h"
#include <openssl/sha.h>
#include "config.h"

class Player;

class Open_Protocol
{
  /* Open Data */
  int open_cnt[maximum_number_of_ssl_connections];
  int counter[maximum_number_of_ssl_connections];
  vector<vector<vector<gfp>>> macs;
  vector<vector<gfp>> vals;

  // Add vectors to the MAC and Value list above
  void AddToMacs(const vector<Share> &shares, int connection);
  void AddToValues(const vector<gfp> &shares, int connection);

  // Hash function to define the hash for checking when type!=Full
  vector<SHA256_CTX> sha256;

  // This is memory which we keep around for buffering IO
  // It stops us having to create/delete memory on every
  // receive operation
  mutable buffer buff;

  //number of connections used to send/receive data through openssl
  unsigned int number_of_used_connections = 3;

public:
  Open_Protocol();
  ~Open_Protocol();

  /* These take vectors of shares and values
   *  - Implicit assume that the amount of data being sent does
   *    not overload the OS
   * Begin and End expect the same arrays values and S passed to them
   * and they expect values to be of the same size as S
   * The connection is zero for START/STOP OPENs and one for private IO commands
   */
  void Open_To_All_Begin(vector<gfp> &values, const vector<Share> &S, Player &P,
                         int connection, bool verbose= false);
  void Open_To_All_End(vector<gfp> &values, const vector<Share> &S, Player &P,
                       int connection, bool verbose= false);

  /* First routine called by all bar player_num
   * Second routines called by player_num only
   * This is a naive method, with no checking etc
   * Used in the offline phase. Not for use in the online phase
   * No need to do these on different connections etc
   */
  void Open_To_One_Begin(unsigned int player_num, const vector<Share> &S,
                         Player &P);
  void Open_To_One_End(vector<gfp> &values, const vector<Share> &S, Player &P);

  // Runs MAC check or Hash check
  // Usually called automatically, unless you need to do it
  // yourself (e.g. before an open/end of protocol)
  // Takes in some auxillary string which is also checked
  // Checks what was opened on connection; the messages go over channel if it
  // is given (needed when connection still has an open that has not ended)
  void RunOpenCheck(Player &P, const string &aux, int connection, bool verbose= false, int channel= -1);

  // True if something was opened on connection since its last check
  bool needs_check(int connection) const
  {
    return open_cnt[connection] > 0;
  }

  void Increase_Number_Of_Used_Connections(unsigned int connections);
};

#endif
