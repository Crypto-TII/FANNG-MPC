/* Checks for #39: Plaintext add reduces p to 0, infinity_norm counts negative
 * coefficients at level 0.
 * Generate_Parameters: see the note in main.
 * Build and run: make -C Test Test-FHE-fixes.x && Test/Test-FHE-fixes.x */

#include "FHE/FFT.h"
#include "FHE/FHE_Params.h"
#include "FHE/Plaintext.h"
#include "FHE/Rq_Element.h"
#include "Math/gfp.h"
#include <iostream>
using namespace std;

extern bigint make_prime(int lg2, int N, const bigint &q= 0, const bigint &x= 0);

int main()
{
  int fails= 0;
  unsigned int N= 4;
  bigint p= make_prime(10, N), p0= make_prime(40, N), p1= make_prime(45, N, p, p0);
  Ring Rg;
  Rg.initialize(2 * N);

  // 1. Plaintext add: (p-1) + 1 must give 0, not p
  gfp::init_field(p);
  FFT_Data PTD(Rg, gfp::get_ZpD());
  Plaintext x(PTD), y(PTD), z(PTD);
  vector<bigint> vx(N, p - 1), vy(N, 1);
  x.set_poly(vx);
  y.set_poly(vy);
  add(z, x, y);
  for (unsigned int i= 0; i < N; i++)
    if (z.coeff(i) != 0)
      {
        cout << "FAIL plaintext add: coeff " << i << " = " << z.coeff(i) << endl;
        fails++;
      }

  // 2. infinity_norm at level 0 with all coefficients -5 must be 5
  Zp_Data Z0(p0), Z1(p1);
  vector<FFT_Data> FFTD(2);
  FFTD[0]= FFT_Data(Rg, Z0);
  FFTD[1]= FFT_Data(Rg, Z1);
  Rq_Element r(FFTD, polynomial, polynomial);
  vector<bigint> neg(N, -5);
  r.from_vec(neg, 0);
  bigint norm= r.infinity_norm();
  if (norm != 5)
    {
      cout << "FAIL infinity_norm at level 0: " << norm << ", expected 5" << endl;
      fails++;
    }

  // Generate_Parameters now uses its NewHopeB_t argument. Not checked here: the
  // moduli search moves in 10-bit steps, and the result for N=32768 is the same
  // with the old and the new formula.

  cout << (fails ? "FAIL" : "PASS") << " (" << fails << " failures)" << endl;
  return fails ? 1 : 0;
}
