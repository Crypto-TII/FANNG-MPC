/*
Copyright (c) 2026, Technology Innovation Institute, Abu Dhabi.
All rights reserved.
*/

/* Known-answer test: CBC_MAC (key 0, zero padding) must equal the last block
 * of AES-128-CBC (key 0, IV 0) from OpenSSL over the zero-padded message,
 * for many lengths and for the message fed in one or several Update calls.
 * Add -DCBC_MAC_FORCE_C to test the C (non-AES-NI) path.
 * Build: g++ -O2 -maes -msse4.1 -I src Test/Test-CBC-MAC.cpp src/Tools/CBC-MAC.cpp src/Tools/aes.cpp src/Tools/aes-ni.cpp -lcrypto
 */
#include "Tools/CBC-MAC.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <openssl/evp.h>
#include <vector>

using namespace std;

static void reference(const vector<uint8_t> &m, uint8_t out[16])
{
  memset(out, 0, 16);
  if (m.empty())
    {
      return;
    }
  vector<uint8_t> padded(m);
  padded.resize((m.size() + 15) / 16 * 16, 0);
  vector<uint8_t> ct(padded.size() + 16);
  uint8_t key[16]= {0}, iv[16]= {0};
  int len= 0;
  EVP_CIPHER_CTX *ctx= EVP_CIPHER_CTX_new();
  EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, key, iv);
  EVP_CIPHER_CTX_set_padding(ctx, 0);
  EVP_EncryptUpdate(ctx, ct.data(), &len, padded.data(), padded.size());
  EVP_CIPHER_CTX_free(ctx);
  memcpy(out, ct.data() + padded.size() - 16, 16);
}

int main()
{
  srand(1);
  int failures= 0, cases= 0;
  for (unsigned int n= 0; n <= 100; n++)
    {
      vector<uint8_t> m(n);
      for (auto &b : m)
        {
          b= rand() & 0xff;
        }
      uint8_t want[16], got[16];
      reference(m, want);
      // Feed in pieces of size step (step 0 = all at once)
      for (unsigned int step= 0; step <= 17; step++)
        {
          CBC_MAC cm;
          if (step == 0)
            {
              cm.Update(m.data(), n);
            }
          else
            {
              for (unsigned int i= 0; i < n; i+= step)
                {
                  cm.Update(m.data() + i, min(step, n - i));
                }
            }
          cm.Finalize(got);
          cases++;
          if (memcmp(got, want, 16) != 0)
            {
              failures++;
              if (failures <= 5)
                {
                  printf("FAIL length %u step %u\n", n, step);
                }
            }
        }
    }
  printf("%s: %d of %d cases match OpenSSL AES-128-CBC\n", failures ? "FAIL" : "PASS", cases - failures, cases);
  return failures != 0;
}
