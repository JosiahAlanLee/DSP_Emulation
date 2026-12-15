// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#include "Dream.hpp"
#include <cstdint>
// See docs/WATCHTOWER.md for the table witness and address convention.
namespace watchtower {
inline constexpr char tables[4][13][13] = {
    {"RZILAFAYTLPA", "ARDZAIDPALAM", "CZONSAROYAVB", "TOITTZOPACOC", "SIGASOMRBZNH", "FMONDATDIARI",
     "OROIBAHAOZPI", "TNABRVIXGASD", "OIIITTPALOAI", "ABAMOOOACUCA", "NAOCOTTNPRNT", "OCANMAGOTROI",
     "SHIALRAPMZOX"},
    {"TAOADVPTDNIM", "AABCOOROMEBB", "TOGCONXMALGM", "NHODDIALEAOC", "PATAXIOVSPSN", "SAAIXAARVROI",
     "MPHARSLGAIOL", "MAMGLOINLIRX", "OLAADNGATAPA", "PALCOIDXPACN", "NDAZNZIVAASA", "IIDPONSDASPI",
     "XRINHTARNDIL"},
    {"BOAZAROPHARA", "UNNAXOPSONDN", "AIGRANOOMAGG", "ORPMNINGBEAL", "RSONIZIRLEMV", "IZINRCZIAMHL",
     "MORDIALHCTGA", "OCANCHIASOMT", "ARBIZMIILPIZ", "OPANALAMSMAP", "DOLOPINIANBA", "RXPAOCSIZIXP",
     "AXTIRVASTRIM"},
    {"DONPATDANVAA", "OLOAGEOOBAUA", "OPAMNOVGMDNM", "APLSTEDECAOP", "SCMIOONAMLOX", "VARSGDLBRIAP",
     "OIPTEAAPDOCE", "PSUACNRZIRZA", "SIODAOINRZFM", "DALTTDNADIRE", "DIXOMONSIOSP", "OODPZIAPANLI",
     "RGOANNPACRAR"}};
inline uint8_t lookup(uint8_t table, uint8_t offset, uint8_t word) {
    int cell = (int(word) + offset) % 156;
    return tables[table & 3][cell / 12][cell % 12] - 'A';
}
struct Loop {
    std::array<uint8_t, 16> seed{};
    std::array<namadream::Dream, 2> voices{};
    int write = 0, pos = 0;
    bool filled = false;
    float pitch = 0;
    uint8_t address = 0;
    bool start = false;
    static float tick(namadream::Dream &v, float x) {
        v.step(0, {}, true);
        return v.step(x, {10, 0, 0, 0}, true);
    }
    void step(uint8_t table, uint8_t offset, float v, bool rising, bool reset) {
        stepMapped(v, rising, reset, [=](uint8_t word) { return lookup(table, offset, word); });
    }
    template <class Map> void stepMapped(float v, bool rising, bool reset, Map map) {
        start = false;
        if (reset) {
            *this = {};
            return;
        }
        if (!rising)
            return;
        start = pos == 0;
        int note;
        if (!filled) {
            float x = std::isfinite(v) ? std::clamp(v, -5.f, 5.f) * 12.f : 0.f;
            note = 60 + int(x + (x < 0 ? -.5f : .5f));
            seed[pos] = note;
            address = pos;
        } else {
            float answer = tick(voices[1 - write], 0);
            address = map(uint8_t(answer * 12.f + 60.5f));
            note = seed[address & 15];
        }
        pitch = tick(voices[write], (note - 60) / 12.f);
        if (++pos == 16) {
            pos = 0;
            filled = true;
            write = 1 - write;
            voices[write] = {};
        }
    }
};
} // namespace watchtower
