/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include "aes.h"

inline __m128i AES_128_ASSIST(__m128i temp1, __m128i temp2)
{
  __m128i temp3;
  temp2= _mm_shuffle_epi32(temp2, 0xff);
  temp3= _mm_slli_si128(temp1, 0x4);
  temp1= _mm_xor_si128(temp1, temp3);
  temp3= _mm_slli_si128(temp3, 0x4);
  temp1= _mm_xor_si128(temp1, temp3);
  temp3= _mm_slli_si128(temp3, 0x4);
  temp1= _mm_xor_si128(temp1, temp3);
  temp1= _mm_xor_si128(temp1, temp2);
  return temp1;
}

void aes_128_schedule(uint8_t *key, const uint8_t *userkey)
{
  __m128i temp1, temp2;
  __m128i *Key_Schedule= (__m128i *) key;
  temp1= _mm_loadu_si128((__m128i *) userkey);
  Key_Schedule[0]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x1);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[1]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x2);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[2]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x4);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[3]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x8);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[4]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x10);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[5]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x20);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[6]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x40);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[7]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x80);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[8]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x1b);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[9]= temp1;
  temp2= _mm_aeskeygenassist_si128(temp1, 0x36);
  temp1= AES_128_ASSIST(temp1, temp2);
  Key_Schedule[10]= temp1;
}

void aes_128_encrypt(uint8_t *out, const uint8_t *in, const uint8_t *key)
{
  __m128i tmp;
  tmp= _mm_loadu_si128(&((__m128i *) in)[0]);
  tmp= aes_128_encrypt(tmp, key);
  _mm_storeu_si128(&((__m128i *) out)[0], tmp);
}
