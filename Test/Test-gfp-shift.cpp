/* Check for #38: gfp SHL keeps the carry out of the top limb and accepts
 * shifts of 64 or more; SHR accepts them too. Compared with bigint arithmetic.
 * Build and run: make -C Test Test-gfp-shift.x && Test/Test-gfp-shift.x */

#include "Math/gfp.h"
#include <iostream>
using namespace std;

int main()
{
  bigint p("340282366920938463463374607431768211507"); // the prime of test set 1
  gfp::init_field(p);
  int fails= 0;
  bigint xs[]= {p - 1, p / 2 + 12345, bigint(1) << 100, bigint(3)};
  int ns[]= {1, 7, 63, 64, 65, 100, 130};
  for (const bigint &xv : xs)
    for (int n : ns)
      {
        gfp x, l, r;
        x.assign(xv);
        l.SHL(x, n);
        r.SHR(x, n);
        bigint el= (xv << n) % p, er= xv >> n, gl, gr;
        to_bigint(gl, l);
        to_bigint(gr, r);
        if (gl != el || gr != er)
          {
            cout << "FAIL x=" << xv << " n=" << n << " SHL " << gl << " (want " << el << ") SHR " << gr
                 << " (want " << er << ")" << endl;
            fails++;
          }
      }
  cout << (fails ? "FAIL" : "PASS") << " (" << fails << " failures)" << endl;
  return fails ? 1 : 0;
}
