#pragma once

#include <optional>

namespace shekinah::media {

enum class VideoDecodePath {
    hardware_accelerated,
    software_fallback,
};

struct VideoDecodePolicy {
    bool prefer_hardware{true};
    bool allow_software_fallback{true};
};

[[nodiscard]] std::optional<VideoDecodePath> choose_video_decode_path(
    VideoDecodePolicy policy, bool hardware_available) noexcept;

enum class VideoPlaybackState {
    empty,
    loading,
    playing,
    paused,
    error,
};

class VideoPlaybackStateMachine final {
public:
    void request_load() noexcept;
    void report_playing() noexcept;
    void request_pause() noexcept;
    void request_play() noexcept;
    void report_error() noexcept;
    void clear() noexcept;

    [[nodiscard]] VideoPlaybackState state() const noexcept { return state_; }

private:
    VideoPlaybackState state_{VideoPlaybackState::empty};
};

}  // namespace shekinah::media
