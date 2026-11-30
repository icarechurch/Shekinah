#include "shekinah/media/video_playback.hpp"

namespace shekinah::media {

std::optional<VideoDecodePath> choose_video_decode_path(
    VideoDecodePolicy policy, bool hardware_available) noexcept {
    if (policy.prefer_hardware && hardware_available) {
        return VideoDecodePath::hardware_accelerated;
    }
    if (policy.allow_software_fallback) {
        return VideoDecodePath::software_fallback;
    }
    if (hardware_available) {
        return VideoDecodePath::hardware_accelerated;
    }
    return std::nullopt;
}

void VideoPlaybackStateMachine::request_load() noexcept {
    state_ = VideoPlaybackState::loading;
}

void VideoPlaybackStateMachine::report_playing() noexcept {
    state_ = VideoPlaybackState::playing;
}

void VideoPlaybackStateMachine::request_pause() noexcept {
    if (state_ == VideoPlaybackState::playing || state_ == VideoPlaybackState::loading) {
        state_ = VideoPlaybackState::paused;
    }
}

void VideoPlaybackStateMachine::request_play() noexcept {
    if (state_ == VideoPlaybackState::paused || state_ == VideoPlaybackState::loading) {
        state_ = VideoPlaybackState::playing;
    }
}

void VideoPlaybackStateMachine::report_error() noexcept {
    state_ = VideoPlaybackState::error;
}

void VideoPlaybackStateMachine::clear() noexcept {
    state_ = VideoPlaybackState::empty;
}

}  // namespace shekinah::media
