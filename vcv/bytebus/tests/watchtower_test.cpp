#include "../src/engine/Watchtower.hpp"
#include <cassert>
int main() {
    constexpr uint32_t hashes[] = {2676755813u, 979535057u, 1936493899u, 1055623693u};
    for (int t = 0; t < 4; t++) {
        uint32_t h = 2166136261u;
        for (int i = 0; i < 256; ++i) {
            auto n = watchtower::lookup(t, 0, i);
            assert(n < 26);
            h = (h ^ n) * 16777619u;
            assert(watchtower::lookup(t, 155, i) == watchtower::lookup(t, 0, (i + 155) % 156));
        }
        assert(h == hashes[t]);
    }
    watchtower::Loop l;
    for (int g = 0; g < 5; ++g) {
        int j = 0;
        for (int n : {54, 58, 53, 53, 51, 50, 47, 48, 49, 49, 49, 49, 49, 49, 49, 49}) {
            l.step(0, 0, (n - 60) / 12.f, true, false);
            assert(l.start == (j++ == 0));
            if (g >= 3)
                assert(std::round(12 * l.pitch) == -11);
            auto prev = l.pitch;
            l.step(0, 0, 2, false, false);
            assert(!l.start && prev == l.pitch);
        }
    }
    l.step(0, 0, 2, true, true);
    assert(!l.filled && l.pitch == 0);
}
