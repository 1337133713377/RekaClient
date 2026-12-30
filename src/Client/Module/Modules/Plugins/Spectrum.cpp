#include "Spectrum.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

std::vector<float> Spectrum::of(const std::span<const float, length> samples, const size_t bands) {
    constexpr float pi = std::numbers::pi_v<float>;

    // The ends are faded, or the cut would be heard as a noise. The order is the one that the transform below needs.
    std::array<std::complex<float>, length> waves;
    for (size_t i = 0, reversed = 0; i < length; i++) {
        const float fade = 0.5f - 0.5f * std::cos(2 * pi * static_cast<float>(i) / static_cast<float>(length - 1));
        waves[reversed] = samples[i] * fade;
        size_t bit = length >> 1;
        for (; reversed & bit; bit >>= 1) reversed ^= bit;
        reversed ^= bit;
    }
    for (size_t size = 2; size <= length; size <<= 1) {
        const std::complex<float> step = std::polar(1.f, -2 * pi / static_cast<float>(size));
        for (size_t start = 0; start < length; start += size) {
            std::complex<float> turn = 1;
            for (size_t i = start; i < start + size / 2; i++) {
                const std::complex<float> even = waves[i], odd = waves[i + size / 2] * turn;
                waves[i] = even + odd;
                waves[i + size / 2] = even - odd;
                turn *= step;
            }
        }
    }

    constexpr float lowest = 45, highest = 14000, binWidth = static_cast<float>(rate) / static_cast<float>(length);
    const auto loudness = [&](const float bin) { // Between two bins for the low pitches, which are closer than that
        const size_t before = static_cast<size_t>(bin);
        const float share = bin - static_cast<float>(before);
        return std::abs(waves[before]) * (1 - share) + std::abs(waves[before + 1]) * share;
    };
    std::vector<float> result(bands);
    for (size_t band = 0; band < bands; band++) {
        const auto pitch = [&](const size_t i) { return lowest * std::pow(highest / lowest, static_cast<float>(i) / static_cast<float>(bands)); };
        const float from = pitch(band) / binWidth, to = pitch(band + 1) / binWidth;
        float loudest = loudness((from + to) / 2);
        for (float bin = std::ceil(from); bin < to; bin++) loudest = std::max(loudest, loudness(bin));

        // In decibels, like the ear. Music has less and less strength as it goes up: 3 dB for each octave make up for it.
        const float strength = 4 * loudest / static_cast<float>(length);
        const float decibels = 20 * std::log10(strength + 1e-6f) + 3 * std::log2((from + to) / 2 * binWidth / 1000);
        result[band] = std::clamp((decibels + 60) / 55, 0.f, 1.f);
    }
    return result;
}
