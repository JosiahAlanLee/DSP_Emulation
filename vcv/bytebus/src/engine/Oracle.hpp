// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace oracle {
// Row-major cell of each harmonic, by order 3 through 9.
constexpr int cells[7][81] = {
    {1, 8, 3, 6, 4, 2, 5, 0, 7},
    {3, 13, 14, 0, 8, 6, 5, 11, 4, 10, 9, 7, 15, 1, 2, 12},
    {2, 23, 19, 10, 6, 11, 7, 3, 24, 15, 20, 16, 12, 8, 4, 9, 0, 21, 17, 13, 18, 14, 5, 1, 22},
    {1, 14, 6, 30, 25, 2, 8,  18, 13, 22, 35, 27, 33, 28, 23, 29, 21, 34,
     4, 17, 9, 15, 10, 5, 11, 3,  16, 19, 32, 24, 12, 7,  20, 26, 0,  31},
    {3,  46, 40, 34, 21, 15, 9,  16, 10, 4,  47, 41, 28, 22, 29, 23, 17,
     11, 5,  48, 35, 42, 36, 30, 24, 18, 12, 6,  13, 0,  43, 37, 31, 25,
     19, 26, 20, 7,  1,  44, 38, 32, 39, 33, 27, 14, 8,  2,  45},
    {63, 1,  2,  60, 59, 5,  6,  56, 8,  54, 53, 11, 12, 50, 49, 15, 16, 46, 45, 19, 20, 42,
     41, 23, 39, 25, 26, 36, 35, 29, 30, 32, 31, 33, 34, 28, 27, 37, 38, 24, 40, 22, 21, 43,
     44, 18, 17, 47, 48, 14, 13, 51, 52, 10, 9,  55, 7,  57, 58, 4,  3,  61, 62, 0},
    {4,  77, 69, 61, 53, 36, 28, 20, 12, 21, 13, 5,  78, 70, 62, 45, 37, 29, 38, 30, 22,
     14, 6,  79, 71, 54, 46, 55, 47, 39, 31, 23, 15, 7,  80, 63, 72, 64, 56, 48, 40, 32,
     24, 16, 8,  17, 0,  73, 65, 57, 49, 41, 33, 25, 34, 26, 9,  1,  74, 66, 58, 50, 42,
     51, 43, 35, 18, 10, 2,  75, 67, 59, 68, 60, 52, 44, 27, 19, 11, 3,  76},
};
struct Yarrow {
    unsigned seed = 0, mode = 0;
    uint32_t rng = 0;
    bool coins = false, ready = false;
    uint8_t present = 0, future = 0;
    uint8_t change() const { return present ^ future; }
    bool process(unsigned key, unsigned behavior, bool threeCoins, bool clockEdge, bool resetEdge) {
        bool first = resetEdge || !ready || seed != key || mode != behavior || coins != threeCoins;
        if (!first && !clockEdge)
            return false;
        if (first) {
            rng = seed = key;
            mode = behavior;
            coins = threeCoins;
            ready = true;
        }
        if (!first && mode == 2 && change()) {
            present ^= change() & -int(change());
            return true;
        }
        bool carry = !first && mode == 1;
        present = carry ? future : 0;
        future = 0;
        for (int i = 0; i < 6; i++) {
            rng = 1664525u * rng + 1013904223u;
            int draw = rng >> 28;
            int bit = 1 << i;
            if (!carry && draw >= 4 && draw < 12)
                present |= bit;
            bool yang = present & bit;
            int lower = coins ? 2 : 3;
            bool move = carry ? draw < (coins  ? 4
                                        : yang ? 6
                                               : 2)
                              : (draw >= lower && draw < lower + 4);
            if (move != yang)
                future |= bit;
        }
        return true;
    }
};

struct Kamea {
    double phase = 0, shift = 0;
    float level[6] = {}, banks[6] = {};
    float process(int n, float scan, bool columns, float offset, float morph, int a, int b,
                  float pitch, float dt) {
        n = std::clamp(n, 3, 9);
        float step = 261.625565f * std::exp2(std::clamp(pitch, -10.f, 6.f)) * dt;
        phase += step;
        phase -= std::floor(phase);
        shift += step * offset;
        shift -= std::floor(shift);
        constexpr double tau = 6.283185307179586;
        double c = std::cos(tau * phase), s = std::sin(tau * phase);
        double x = std::cos(tau * shift), y = std::sin(tau * shift);
        float rows[9] = {};
        banks[4] = banks[5] = 0;
        for (int h = 1; h <= n * n; h++) {
            float frequency = step * (h + offset);
            if (frequency >= .5f)
                break;
            double next = x * c - y * s;
            y = y * c + x * s;
            x = next;
            float partial = y * std::min(1.f, 20 * (.5f - frequency));
            int cell = cells[n - 3][h - 1], r = cell / n, col = cell % n;
            rows[columns ? col : r] += partial;
            if (r == col)
                banks[4] += partial;
            if (r + col == n - 1)
                banks[5] += partial;
        }
        float pos = std::clamp(scan, 0.f, 1.f) * n;
        int start = int(pos);
        float frac = pos - start, mix = 0;
        for (int i = 0; i < 6; i++) {
            if (i < 4)
                banks[i] = (1 - frac) * rows[(start + i) % n] + frac * rows[(start + i + 1) % n];
            float weight = (1 - morph) * ((a >> i) & 1) + morph * ((b >> i) & 1);
            level[i] += (.06f + .94f * weight - level[i]) * std::min(1.f, 300 * dt);
            banks[i] *= level[i] / n;
            mix += banks[i];
        }
        return mix / 3;
    }
};
} // namespace oracle
