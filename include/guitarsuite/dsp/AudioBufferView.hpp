#pragma once

#include <cstddef>

namespace guitarsuite::dsp {

// Non-owning, planar audio view. The caller owns the memory and guarantees that
// each channel contains at least frameCount samples. No allocation is performed.
struct AudioBufferView final {
    float* const* channels{nullptr};
    std::size_t channelCount{0};
    std::size_t frameCount{0};

    [[nodiscard]] bool isValid() const noexcept {
        if (channels == nullptr || channelCount == 0) {
            return false;
        }
        for (std::size_t channel = 0; channel < channelCount; ++channel) {
            if (channels[channel] == nullptr) {
                return false;
            }
        }
        return true;
    }
};

} // namespace guitarsuite::dsp
