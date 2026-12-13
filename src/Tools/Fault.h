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
#else
inline bool fault(const char *, int= -1)
{
  return false;
}
#endif

#endif
