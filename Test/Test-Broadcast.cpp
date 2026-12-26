/*
Copyright (c) 2026, Technology Innovation Institute, Abu Dhabi.
All rights reserved.
*/

#define CATCH_CONFIG_MAIN

#include <catch2/catch.hpp>
#include <memory>
#include <thread>

#include "System/Networking.h"
#include "System/Player.h"

using namespace std;

/* Four players on this machine: 0 and 1 are honest, 2 and 3 work together. They send the same three
 * bytes to both honest players, but cut them in another place for player 1.
 */
static const unsigned int n= 4;

static bool honest_check_passes(Player &P)
{
  vector<string> o(n);
  o[P.whoami()]= "honest";
  P.Broadcast_Receive(o, true, 0);
  try
    {
      P.Check_Broadcast(0);
    }
  catch (hash_fail &)
    {
      return false;
    }
  return true;
}

static void dishonest(Player &P, bool cheat)
{
  const string cut[2][2]= {{"ab", "c"}, {"a", "bc"}};
  string message;
  for (unsigned int i= 0; i < 2; i++)
    {
      P.send_to_player(i, cut[cheat ? i : 0][P.whoami() - 2], 0);
      P.receive_from_player(i, message, 0);
    }
  // In the check each honest player gets its own hash back
  for (unsigned int i= 0; i < 2; i++)
    {
      P.receive_from_player(i, message, 0);
      P.send_to_player(i, message, 0);
    }
}

static vector<bool> honest_players_accept(bool cheat)
{
  SystemData SD(n, "RootCA.crt", vector<string>(n, "127.0.0.1"),
                {"Player1.crt", "Player2.crt", "Player3.crt", "Player4.crt"}, {"P1", "P2", "P3", "P4"});
  vector<unsigned int> ports= {14100, 14101, 14102, 14103};
  vector<unique_ptr<Player>> players(n); // stay connected until all are done
  vector<int> accepts(n);
  vector<thread> threads;
  for (unsigned int me= 0; me < n; me++)
    {
      threads.emplace_back([&, me]() {
        SSL_CTX *ctx;
        Init_SSL_CTX(ctx, me, SD, "Auto-Test-Data/");
        int server;
        vector<vector<vector<int>>> sockets(1, vector<vector<int>>(n, vector<int>(1)));
        Get_Connections(server, sockets, ports, me, SD, 0);
        players[me].reset(new Player(me, SD, 0, ctx, sockets[0], {}, 0));
        if (me < 2)
          {
            accepts[me]= honest_check_passes(*players[me]);
          }
        else
          {
            dishonest(*players[me], cheat);
          }
        close(server);
        Destroy_SSL_CTX(ctx);
      });
    }
  for (thread &t : threads)
    {
      t.join();
    }
  return {accepts[0] == 1, accepts[1] == 1};
}

TEST_CASE("the broadcast check passes when both honest players get the same messages")
{
  REQUIRE(honest_players_accept(false) == vector<bool>{true, true});
}

TEST_CASE("the broadcast check fails when two players cut the same bytes differently")
{
  REQUIRE(honest_players_accept(true) == vector<bool>{false, false});
}
