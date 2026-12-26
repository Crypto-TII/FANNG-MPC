/* Check for #40: two online threads, each with its own storage object (and database connection), take
 * garbled circuits and daBits from the same store at the same time. Of 21 rows, thread 0 must get
 * exactly the first 11 and thread 1 the other 10, whatever the timing, so thread t gets the same rows
 * on every player and nothing is given twice. Circuits are checked in MySQL and in files.
 * With ignore_share_db_count=0 and ignore_dabit_db_count=0 a further load must fail: all rows are used.
 * Build: make -C Test Test-GC-Threads.x
 * Usage: Test-GC-Threads.x URL USER DATABASE (password in MYSQL_PASSWORD)
 * It empties garbled_circuit and authenticated_material of DATABASE: use a test database only. */

#include "GC/Garbled_Circuit_Storage.h"
#include "GC-Test-Utils.h"
#include <cppconn/statement.h>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <thread>
using namespace std;

const int total= 21, part[3]= {0, 11, 21}, player= 0, type= 5;
const bigint prime("170141183460469231731687303715887185921"); // of test set 18
int fails= 0;

// load(t, n) loads n rows as thread t and returns their numbers
void check(const string &what, bool marks_rows, const function<vector<int>(int, int)> &load)
{
  vector<int> got[2];
  bool more[2]= {false, false};
  auto worker= [&](int t) {
    gfp::init_field(prime); // per thread
    try
      {
        got[t]= load(t, part[t + 1] - part[t]);
      }
    catch (exception &e)
      {
        cout << what << " thread " << t << ": " << e.what() << endl;
      }
    try
      {
        load(t, 1);
        more[t]= true;
      }
    catch (exception &)
      {
      }
  };
  thread a(worker, 0), b(worker, 1);
  a.join();
  b.join();
  int bad= 0;
  for (int t= 0; t < 2; t++)
    {
      vector<int> want;
      for (int i= part[t]; i < part[t + 1]; i++)
        want.push_back(i);
      bad+= got[t] != want;
      bad+= marks_rows && more[t];
      cout << what << ", thread " << t << " got rows";
      for (int i : got[t])
        cout << " " << i;
      cout << (more[t] ? ", then one more" : ", then no more") << endl;
    }
  cout << (bad ? "WRONG " : "ok ") << what << endl;
  fails+= bad;
}

int main(int argc, char **argv)
{
  if (argc < 4 || !getenv("MYSQL_PASSWORD"))
    {
      cerr << "usage: URL USER DATABASE, password in MYSQL_PASSWORD" << endl;
      return 2;
    }
  string url= argv[1], user= argv[2], db= argv[3], pw= getenv("MYSQL_PASSWORD");
  gfp::init_field(prime);
  gf2n::init_field(128);
  aBit::set_nplayers(2);
  ShareData SD;
  SD.Initialize_Full_Threshold(2);
  SD.nmacs= 1;
  Share::init_share_data(SD);

  const Choicebits choicebits({1, 1, 0});
  vector<Base_Garbled_Circuit> circuits(total, create_garbled_circuit()); // circuit i has i as its one label
  vector<Dabit<aBit>> dabits;                   // daBit i has i as its share mod p
  for (int i= 0; i < total; i++)
    {
      gf2n label;
      label.assign(i);
      circuits[i].set_one_label({label});
      Share s(player);
      s.set_share(0, gfp(i));
      aBit b;
      b.assign_zero();
      dabits.push_back(Dabit<aBit>(s, b));
    }
  auto number= [](const Base_Garbled_Circuit &c) { return (int) c.get_one_label().at(0).get_word(); };

  auto storage= [&]() { return make_shared<MySQL_Garbled_Circuit_Storage>(make_shared<MySQL_Controller>(url, user, pw, db), 100); };
  {
    auto setup= make_shared<MySQL_Controller>(url, user, pw, db);
    unique_ptr<sql::Statement> st{setup->connection->createStatement()};
    st->execute("TRUNCATE TABLE garbled_circuit");
    st->execute("TRUNCATE TABLE authenticated_material");
  }
  storage()->save(circuits, choicebits, type, player);
  storage()->save_dabits(dabits, choicebits, Dabit<aBit>::get_ID(), player);

  shared_ptr<MySQL_Garbled_Circuit_Storage> mine[2]= {storage(), storage()};
  mine[0]->set_thread(0, 2);
  mine[1]->set_thread(1, 2);
  check("circuits in MySQL", ignore_share_db_count == 0, [&](int t, int n) {
    mine[t]->use_thread_window(choicebits, type, player);
    vector<int> out;
    for (auto &c : mine[t]->read(n, choicebits, type, player))
      out.push_back(number(c));
    return out;
  });
  check("daBits in MySQL", ignore_dabit_db_count == 0, [&](int t, int n) {
    mine[t]->use_dabit_window(choicebits, Dabit<aBit>::get_ID(), player);
    vector<int> out;
    for (auto &d : mine[t]->read_dabits<aBit>(n, choicebits, Dabit<aBit>::get_ID(), player))
      {
        bigint x;
        to_bigint(x, d.get_bp().get_share(0));
        out.push_back((int) x.get_ui());
      }
    return out;
  });

  char folder[]= "/tmp/fanng-gc-XXXXXX";
  if (!mkdtemp(folder))
    return 2;
  File_System_Garbled_Circuit_Storage(folder).save(circuits, choicebits, type, player);
  auto files= [&]() { return make_shared<File_System_Garbled_Circuit_Storage>(folder); };
  shared_ptr<File_System_Garbled_Circuit_Storage> my_files[2]= {files(), files()};
  my_files[0]->set_thread(0, 2);
  my_files[1]->set_thread(1, 2);
  check("circuits in files", true, [&](int t, int n) {
    my_files[t]->use_thread_window(choicebits, type, player);
    vector<int> out;
    for (auto &c : my_files[t]->read(n, choicebits, type, player))
      out.push_back(number(c));
    return out;
  });
  remove((string(folder) + "/Garbled-Circuits-Storage-" + to_string(type) + "-P" + to_string(player)).c_str());
  remove(folder);

  cout << (fails ? "FAIL" : "PASS") << endl;
  return fails ? 1 : 0;
}
