// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace seance {

// Observe Rack-volt input/output pairs without changing the signal. Hashes use
// explicit little-endian IEEE-754 bits and FNV-1a, independent of host endianness.
struct Diagnostics {
    static constexpr uint64_t HASH_BASIS = 14695981039346656037ULL;
    static constexpr float CLIP_VOLTS = 10.f;
    static constexpr float IMPULSE_VOLTS = 1.f;

    uint64_t frames = 0;
    uint64_t inputClipped = 0, outputClipped = 0;
    uint64_t inputInvalid = 0, outputInvalid = 0;
    float inputPeak = 0.f, outputPeak = 0.f;
    uint64_t inputHash = HASH_BASIS, outputHash = HASH_BASIS;

    // 0 idle, 1 waiting for input, 2 waiting for output, 3 measured, 4 timeout.
    int latencyState = 0;
    int measuredLatency = -1;
    uint64_t latencyInputFrame = 0;
    uint64_t latencyRemaining = 0;

    static uint64_t hashByte(uint64_t hash, uint8_t byte) {
        return (hash ^ byte) * 1099511628211ULL;
    }

    static uint64_t hashFloat(uint64_t hash, float value) {
        static_assert(sizeof(float) == sizeof(uint32_t), "32-bit float required");
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        for (int i = 0; i < 4; ++i) hash = hashByte(hash, uint8_t(bits >> (8 * i)));
        return hash;
    }

    static void observe(float value, float& peak, uint64_t& clipped, uint64_t& invalid) {
        if (!std::isfinite(value)) {
            ++invalid;
            return;
        }
        const float magnitude = std::abs(value);
        peak = std::max(peak, magnitude);
        if (magnitude >= CLIP_VOLTS) ++clipped;
    }

    void reset() { *this = Diagnostics{}; }

    void armLatency(uint64_t timeoutFrames) {
        latencyState = timeoutFrames > 0 ? 1 : 4;
        measuredLatency = -1;
        latencyInputFrame = 0;
        latencyRemaining = timeoutFrames;
    }

    void tick(float input, float output) {
        inputHash = hashFloat(inputHash, input);
        outputHash = hashFloat(outputHash, output);
        observe(input, inputPeak, inputClipped, inputInvalid);
        observe(output, outputPeak, outputClipped, outputInvalid);

        if (latencyState == 1 && std::isfinite(input) &&
            std::abs(input) >= IMPULSE_VOLTS) {
            latencyInputFrame = frames;
            latencyState = 2;
        }
        if (latencyState == 2 && std::isfinite(output) &&
            std::abs(output) >= IMPULSE_VOLTS) {
            const uint64_t elapsed = frames - latencyInputFrame;
            measuredLatency = elapsed <= 0x7fffffffULL ? int(elapsed) : -1;
            latencyState = measuredLatency >= 0 ? 3 : 4;
        }
        if (latencyState == 1 || latencyState == 2) {
            if (latencyRemaining > 0) --latencyRemaining;
            if (latencyRemaining == 0) latencyState = 4;
        }
        ++frames;
    }
};

} // namespace seance
