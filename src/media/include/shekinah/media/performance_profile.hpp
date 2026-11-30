#pragma once

#include <chrono>
#include <cstddef>

namespace shekinah::media {

enum class PerformanceMode {
    balanced,
    low_resource,
};

struct PerformanceProfile {
    PerformanceMode mode{PerformanceMode::balanced};
    int target_frame_rate{30};
    int operator_preview_width{960};
    int operator_preview_height{540};
    int video_width{1280};
    int video_height{720};
    std::size_t image_cache_bytes{36ULL * 1024ULL * 1024ULL};
    std::size_t transition_cache_bytes{16ULL * 1024ULL * 1024ULL};

    [[nodiscard]] static PerformanceProfile balanced_profile() noexcept;
    [[nodiscard]] static PerformanceProfile low_resource_profile() noexcept;
    [[nodiscard]] std::chrono::milliseconds frame_interval() const noexcept;
    void set_target_frame_rate(int frames_per_second) noexcept;
};

}  // namespace shekinah::media
