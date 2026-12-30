#pragma once

#include <array>
#include <span>
#include <vector>

/// How loud each pitch of a sound is.
namespace Spectrum {
    constexpr size_t length = 2048; ///< How many samples it takes, a power of two
    constexpr int rate = 48000;     ///< Samples per second

    /// From the low pitches to the high ones, between 0 for silence and 1. Every octave has the same room.
    std::vector<float> of(std::span<const float, length> samples, size_t bands);
}
