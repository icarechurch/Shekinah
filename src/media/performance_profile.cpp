#include "shekinah/media/performance_profile.hpp"

#include <algorithm>

namespace shekinah::media {

PerformanceProfile PerformanceProfile::balanced_profile() noexcept {
    return PerformanceProfile{};
}

PerformanceProfile PerformanceProfile::low_resource_profile() noexcept {
    PerformanceProfile profile;
    profile.mode = PerformanceMode::low_resource;
    profile.target_frame_rate = 24;
    profile.operator_preview_width = 640;
    profile.operator_preview_height = 360;
    profile.video_width = 1280;
    profile.video_height = 720;
    profile.image_cache_bytes = 24ULL * 1024ULL * 1024ULL;
    profile.transition_cache_bytes = 16ULL * 1024ULL * 1024ULL;
    return profile;
}

std::chrono::milliseconds PerformanceProfile::frame_interval() const noexcept {
    const int frames_per_second = std::clamp(target_frame_rate, 1, 60);
    const auto interval = 1000 / frames_per_second;
    return std::chrono::milliseconds{std::max(1, interval)};
}

void PerformanceProfile::set_target_frame_rate(int frames_per_second) noexcept {
    target_frame_rate = std::clamp(frames_per_second, 1, 60);
}

}  // namespace shekinah::media
