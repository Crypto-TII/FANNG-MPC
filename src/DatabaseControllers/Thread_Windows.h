/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef THREAD_WINDOWS_H
#define THREAD_WINDOWS_H

#include <cppconn/connection.h>
#include <functional>
#include <string>
#include <utility>

/* Splits stored material between the online threads, so that no two threads use the same row and thread
 * t uses the same rows on every player. The parts are consecutive. Every element has one owner: with N
 * elements and T threads each thread gets N/T, and the first N%T threads get one more.
 *
 * The parts of all threads are fixed by the first call in this process for a key.
 *   key    names the rows (a table, a player, a type)
 *   group  is the number of rows per element
 *   count  gives the number of rows, id_at the id of the row at a position (from 0) in id order
 *   window becomes the thread's part: ids above .first, up to and including .second
 * Returns the number of rows that were split. */
long thread_window(const std::string &key, unsigned int group, unsigned int thread, unsigned int threads,
                   const std::function<long()> &count, const std::function<int(long)> &id_at,
                   std::pair<int, int> &window);

/* The same for the rows of a MySQL query, given from its " FROM" on, without ORDER BY; this text is the key. */
long thread_window(sql::Connection &connection, const std::string &from, unsigned int group, unsigned int thread,
                   unsigned int threads, std::pair<int, int> &window);

#endif // THREAD_WINDOWS_H
