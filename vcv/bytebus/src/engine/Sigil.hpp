// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#include "Watchtower.hpp"
namespace sigil {
struct Point {
    uint8_t cell, letter;
};
inline Point point(uint8_t path, bool reverse, int phase) {
    int row = (path & 7) / 2;
    bool prefix = path & 1;
    int length = prefix ? 3 : 4;
    int i = phase % length;
    if (reverse)
        i = length - 1 - i;
    if (prefix && !i)
        return {uint8_t(157 + row), uint8_t("EXARP"[row + 1] - 'A')};
    constexpr int cols[] = {0, 1, 3, 4};
    uint8_t cell = 24 + 12 * row + (prefix ? i - 1 : cols[i]);
    return {cell, watchtower::lookup(0, 0, cell)};
}
struct Reader {
    watchtower::Loop loop;
    int phase = 0;
    uint8_t cell = 0, letter = 0, sum = 0;
    void step(uint8_t path, bool reverse, float v, bool edge, bool reset, uint8_t word) {
        if (reset) {
            *this = {};
            return;
        }
        if (edge) {
            auto p = point(path, reverse, phase);
            cell = p.cell;
            letter = p.letter;
            sum = uint8_t(word + letter);
            phase = (phase + 1) % 12;
        }
        loop.stepMapped(v, edge, false, [this](uint8_t w) { return uint8_t(w + letter); });
    }
};
} // namespace sigil
