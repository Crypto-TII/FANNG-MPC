/* Check for #40: two online threads, each with its own database connection,
 * take Beaver triples (3 shares each) from the same table, in both modes
 * (read_then_delete and read). Each thread must get exactly its own fixed
 * part: thread 0 the first 667 triples, thread 1 the next 666, whatever the
 * timing, so thread t gets the same triples on every player. Nothing is given twice
 * and no whole triple is left over.
 * Build: make -C Test Test-Converter-Threads.x
 * Usage: Test-Converter-Threads.x URL USER DATABASE (password in MYSQL_PASSWORD)
 * It empties the share table of DATABASE: use a test database only. */

#include "Converter/Converter_Storage.h"
#include "Converter/Converter_Exceptions.h"
#include <cppconn/statement.h>
#include <cstdlib>
#include <iostream>
#include <thread>
using namespace std;

int main(int argc, char **argv)
{
  if (argc < 4 || !getenv("MYSQL_PASSWORD"))
    {
      cerr << "usage: URL USER DATABASE, password in MYSQL_PASSWORD" << endl;
      return 2;
    }
  string url= argv[1], user= argv[2], db= argv[3], pw= getenv("MYSQL_PASSWORD");
  const unsigned int total= 4000, chunk= 3, channel= 1, player= 0; // 1333 triples and one row that is not a whole triple
  const vector<unsigned int> start= {0, 667 * 3, 1333 * 3}; // rows of thread t: from start[t] to start[t + 1]
  int fails= 0;
  for (int mode= 0; mode < 2; mode++)
    {
      auto setup= make_shared<MySQL_Controller>(url, user, pw, db);
      unique_ptr<sql::Statement> st{setup->connection->createStatement()};
      st->execute("TRUNCATE TABLE share;"); // also restarts the ids at 1
      for (unsigned int i= 0; i < total; i+= 500)
        {
          string q= "INSERT INTO share (PLAYER, CHANNEL, SHARE, MAC_SHARE) VALUES ";
          for (unsigned int j= 0; j < 500; j++)
            q+= string(j ? "," : "") + "(0,1,'s','m')";
          st->execute(q);
        }
      vector<vector<int>> got(2);
      auto worker= [&](int t) {
        MySQL_Converter_Storage storage(make_shared<MySQL_Controller>(url, user, pw, db), 1);
        storage.set_thread(t, 2);
        storage.use_thread_window(channel, 3, player);
        unsigned int n= chunk, type= channel, after= 0, who= player;
        while (true)
          {
            try
              {
                auto shares= mode == 0 ? storage.read_then_delete(n, type, after, who) : storage.read(n, type, after, who);
                for (auto &s : shares)
                  got[t].push_back(s.get_id());
                after= shares.back().get_id();
              }
            catch (Not_Enough_Preprocessed_Elements &)
              {
                break;
              }
            catch (Not_Enough_Matrix_Triple_Elements &)
              {
                break;
              }
          }
      };
      thread a(worker, 0), b(worker, 1);
      a.join();
      b.join();
      int bad= 0;
      for (int t= 0; t < 2; t++)
        {
          if (got[t].size() != start[t + 1] - start[t])
            bad++;
          for (unsigned int i= 0; i < got[t].size(); i++)
            if (got[t][i] != (int) (start[t] + i + 1))
              bad++;
        }
      cout << (mode == 0 ? "read_then_delete" : "read") << ": thread 0 took " << got[0].size() << " (ids "
           << (got[0].empty() ? 0 : got[0].front()) << "-" << (got[0].empty() ? 0 : got[0].back()) << "), thread 1 took "
           << got[1].size() << " (ids " << (got[1].empty() ? 0 : got[1].front()) << "-"
           << (got[1].empty() ? 0 : got[1].back()) << "), wrong " << bad << endl;
      fails+= bad;
    }
  cout << (fails ? "FAIL" : "PASS") << endl;
  return fails ? 1 : 0;
}
