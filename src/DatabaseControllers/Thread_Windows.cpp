/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Thread_Windows.h"
#include <algorithm>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <vector>

using namespace std;

namespace
{
struct Split
{
  long rows;
  vector<pair<int, int>> windows; // one per thread
};
mutex split_mutex;
map<string, Split> splits;
} // namespace

long thread_window(const string &key, unsigned int group, unsigned int thread, unsigned int threads,
                   const function<long()> &count, const function<int(long)> &id_at, pair<int, int> &window)
{
  lock_guard<mutex> guard(split_mutex);
  if (splits.count(key) == 0)
    {
      Split split;
      split.rows= count();
      long elements= split.rows / group;
      auto first_of= [&](long t) { return t * (elements / threads) + min(t, elements % threads); };
      for (unsigned int t= 0; t < threads; t++)
        {
          long first= first_of(t) * group, end= first_of(t + 1) * group;
          // an empty part: no id is above 0 and at most 0
          split.windows.push_back(first == end ? make_pair(0, 0) : make_pair(id_at(first) - 1, id_at(end - 1)));
        }
      splits[key]= split;
    }
  window= splits[key].windows.at(thread);
  return splits[key].rows;
}

long thread_window(sql::Connection &connection, const string &from, unsigned int group, unsigned int thread,
                   unsigned int threads, pair<int, int> &window)
{
  auto number= [&](const string &query) {
    unique_ptr<sql::Statement> statement{connection.createStatement()};
    unique_ptr<sql::ResultSet> result{statement->executeQuery(query)};
    if (!result->next())
      throw runtime_error("rows disappeared while they were split between the threads");
    return result->getInt64(1);
  };
  return thread_window(
      from, group, thread, threads, [&]() { return number("SELECT COUNT(*)" + from); },
      [&](long position) { return (int) number("SELECT ID" + from + " ORDER BY ID ASC LIMIT 1 OFFSET " + to_string(position)); },
      window);
}
