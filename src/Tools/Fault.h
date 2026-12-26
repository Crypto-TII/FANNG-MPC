/*
Copyright (c) 2026, Technology Innovation Institute, Abu Dhabi.
All rights reserved.
*/
#ifndef _Fault
#define _Fault

/* Test-only fault injection for negative tests: each check must abort when
 * its fault is injected. Compiled in only with -DFANNG_FAULT_INJECTION. Then
 * the fault named by the environment variable FANNG_FAULT happens, in the
 * player given by FANNG_FAULT_PLAYER (default 0) when a player is passed.
 */
#ifdef FANNG_FAULT_INJECTION
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
inline bool fault(const char *name, int player= -1)
{
  const char *f= getenv("FANNG_FAULT");
  const char *p= getenv("FANNG_FAULT_PLAYER");
  bool on= f && strcmp(f, name) == 0 && (player < 0 || player == (p ? atoi(p) : 0));
  if (on)
    {
      fprintf(stderr, "FAULT %s injected\n", name);
    }
  return on;
}

/* Changes a message just before player sends it. Fault short_<what> removes
 * the last byte, long_<what> adds one, bad_<what> sets the first one to bad.
 */
inline void tamper(std::string &message, const std::string &what, int player, char bad= 2)
{
  if (message.empty())
    {
      return;
    }
  if (fault(("short_" + what).c_str(), player))
    {
      message.pop_back();
    }
  if (fault(("long_" + what).c_str(), player))
    {
      message+= '1';
    }
  if (fault(("bad_" + what).c_str(), player))
    {
      message[0]= bad;
    }
}
inline void tamper(std::vector<std::string> &messages, const std::string &what, int player, char bad= 2)
{
  for (std::string &message : messages)
    {
      tamper(message, what, player, bad);
    }
}
#else
inline bool fault(const char *, int= -1)
{
  return false;
}
template<class T>
inline void tamper(T &, const char *, int, char= 2)
{
}
#endif

#endif
