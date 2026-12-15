// SPDX-License-Identifier: BSD-3-Clause
#include "../src/engine/Oracle.hpp"
#include <cassert>
#include <iostream>
int main() {
  for (unsigned mode = 0; mode < 3; mode++) {
    oracle::Yarrow y;
    assert(y.process(42, mode, false, false, false));
    assert(y.present == 21 && y.future == 12);
    for (int i = 0; i < 500; i++) {
      auto old = y;
      assert(!y.process(42, mode, false, false, false));
      assert(y.process(42, mode, false, true, false));
      assert(y.present < 64 && y.future < 64);
      if (mode == 1)
        assert(y.present == old.future);
      if (mode == 2 && old.change())
        assert(y.change() == (old.change() & (old.change() - 1)));
    }
    assert(y.process(42, mode, false, true, true) && y.present == 21 &&
           y.future == 12);
  }
  for (bool coins : {false, true}) {
    oracle::Yarrow y;
    int bins[4] = {};
    for (int i = 0; i < 100000; i++) {
      y.process(71, 0, coins, true, false);
      bins[(y.present & 1) + 2 * (y.future & 1)]++;
    }
    int expected[4] = {coins ? 6 : 7, coins ? 2 : 3, coins ? 2 : 1,
                       coins ? 6 : 5};
    for (int j = 0; j < 4; j++)
      assert(std::abs(bins[j] - 6250 * expected[j]) < 700);
  }
  for (int n = 3; n <= 9; n++) {
    int sums[20] = {};
    bool seen[81] = {};
    for (int h = 1; h <= n * n; h++) {
      int cell = oracle::cells[n - 3][h - 1], r = cell / n, c = cell % n;
      assert(cell >= 0 && cell < n * n && !seen[cell]);
      seen[cell] = true;
      sums[r] += h;
      sums[n + c] += h;
      if (r == c)
        sums[2 * n] += h;
      if (r + c == n - 1)
        sums[2 * n + 1] += h;
    }
    for (int i = 0; i < 2 * n + 2; i++)
      assert(sums[i] == n * (n * n + 1) / 2);
    oracle::Kamea k;
    float energy = 0;
    for (int j = 0; j < 48000; j++) {
      float v = k.process(n, j / 48000.f, j > 24000, .15f, .4f, 21, 12, -1,
                          1.f / 48000);
      assert(std::isfinite(v) && std::abs(v) <= 2.001f);
      energy += v * v;
    }
    assert(energy > 1);
    assert(k.process(n, 0, false, 0, 0, 63, 63, 6, 1.f / 24000) == 0);
  }
  std::cout << "Oracle checks passed\n";
}
