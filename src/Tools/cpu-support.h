/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom. 
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.

This code is based on code contributed by Marcel Keller of Data61


*/

#ifndef _CPU_SUPPORT_H_
#define _CPU_SUPPORT_H_

#include "Exceptions/Exceptions.h"

inline bool check_cpu(int func, bool ecx, int feature)
{
  int ax= func, bx, cx= 0, dx;
  __asm__ __volatile__("cpuid"
                       : "+a"(ax), "=b"(bx), "+c"(cx), "=d"(dx));
  return ((ecx ? cx : bx) >> feature) & 1;
}

/* The instructions that src/Makefile compiles for: AES, PCLMUL, SSE4.1, AVX, BMI2 and ADX */
inline bool cpu_is_supported()
{
  return check_cpu(1, true, 25) && check_cpu(1, true, 1) && check_cpu(1, true, 19) &&
         check_cpu(1, true, 28) && check_cpu(7, false, 8) && check_cpu(7, false, 19);
}

#endif /* TOOLS_CPU_SUPPORT_H_ */
