// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace namadream {
struct Dream {
    std::array<int, 16> notes{}, answer{};
    std::array<bool, 4> high{};
    int len = 0, pos = 0, ready = 0, held = 0;
    bool sleeping = false, playing = false;
    // Prefer unheard directed pairs, then follow the inverted interval.
    int next() const {
        int here = ready ? answer[ready - 1] : notes[len - 1];
        int target = here + notes[ready] - notes[(ready + 1) % len];
        std::pair<bool, int> best{true, 1000};
        int chosen = here;
        for (int i = 0; i < len; ++i) {
            int n = notes[i];
            if (n == here)
                continue;
            bool known = false;
            for (int j = 0; j < len; ++j)
                if (notes[j] == here && notes[(j + 1) % len] == n) {
                    known = true;
                    break;
                }
            int distance = std::abs(target - n);
            int prev = notes[len - 1];
            for (int j = 0; j < ready; ++j) {
                if (answer[j] == n)
                    distance += prev == here ? 16 : 4;
                prev = answer[j];
            }
            auto cost = std::make_pair(known, distance);
            if (cost < best) {
                best = cost;
                chosen = n;
            }
        }
        return chosen;
    }
    void incubate() {
        if (ready < len) {
            answer[ready] = next();
            ++ready;
        }
    }
    float step(float v, std::array<float, 4> gates, bool automatic) {
        std::array<bool, 4> rising{};
        for (int i = 0; i < 4; i++) {
            bool was = high[i];
            high[i] = gates[i] >= 1.f || (was && gates[i] > .1f);
            rising[i] = high[i] && !was;
        }
        auto [clock, sleep, recall, forget] = rising;
        if (forget) {
            auto saved = high;
            *this = {};
            high = saved;
            return 0.f;
        }
        if (sleep && len) {
            sleeping = true;
            playing = false;
        }
        if (recall && len) {
            sleeping = false;
            playing = true;
            pos = 0;
            held = notes[len - 1];
        }
        if (sleeping)
            incubate();
        if (clock && !sleeping) {
            if (automatic && !playing && len == 16) {
                playing = true;
                pos = 0;
            } else if (automatic && playing && pos == len) {
                playing = false;
                len = 0;
            }
            if (playing) {
                if (pos == len)
                    pos = 0;
                if (ready <= pos)
                    incubate();
                held = answer[pos++];
            } else {
                ready = 0;
                float x = std::isfinite(v) ? std::clamp(v, -5.f, 5.f) * 12.f : 0.f;
                held = int(x + (x < 0 ? -.5f : .5f));
                if (len == 16)
                    std::rotate(notes.begin(), notes.begin() + 1, notes.end());
                else
                    ++len;
                notes[len - 1] = held;
            }
        }
        return held / 12.f;
    }
};
} // namespace namadream
