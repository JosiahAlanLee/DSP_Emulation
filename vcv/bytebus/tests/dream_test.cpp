#include "../src/engine/Dream.hpp"
#include <cassert>
int main() {
    namadream::Dream d;
    auto tick = [&](int n, bool a = false) {
        d.step(0, {}, a);
        return int(std::round(12 * d.step(n / 12.f, {10, 0, 0, 0}, a)));
    };
    for (int n : {0, 3, 5, 7})
        assert(tick(n) == n);
    d.step(0, {0, 10, 0, 0}, false);
    assert(tick(-12) == 7);
    d.step(0, {}, false);
    assert(d.ready == 4);
    for (int k = 0; k < 2; k++) {
        d.step(0, {0, 0, 10, 0}, false);
        for (int n : {3, 0, 5, 3})
            assert(tick(-12) == n);
    }
    for (int i = 0; i < 2; ++i)
        assert(d.step(1, {10, 10, 10, 10}, true) == 0);
    assert(!d.len);
    for (int i = 0; i < 16; ++i)
        assert(tick(-3, true) == -3);
    for (int i = 0; i < 16; ++i)
        assert(tick(12, true) == -3 && d.playing);
    assert(tick(12, true) == 12 && !d.playing);
}
