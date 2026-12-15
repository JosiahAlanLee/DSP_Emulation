#include "../src/engine/Sigil.hpp"
#include <cassert>
#include <cstring>
int main() {
    const char *names[] = {"CZNS", "XCZ", "TOTT", "ATO", "SIAS", "RSI", "FMND", "PFM"};
    for (int i = 0; i < 8; i++) {
        int n = std::strlen(names[i]);
        for (int p = 0; p < n; p++) {
            assert(sigil::point(i, false, p).letter == names[i][p] - 'A');
            assert(sigil::point(i, true, n - 1 - p).letter == names[i][p] - 'A');
        }
    }
    sigil::Reader r;
    int ids[] = {157, 24, 25};
    for (int j = 0; j < 48; j++) {
        r.step(1, false, 0, true, false, 255);
        assert(r.cell == ids[j % 3] && r.sum == r.letter - 1);
        assert(r.loop.start == (j % 16 == 0));
        r.step(0, false, 0, false, false, 0);
        assert(r.cell == ids[j % 3]);
    }
    r.step(0, false, 0, true, true, 0);
    assert(!r.loop.filled && r.cell == 0);
}
