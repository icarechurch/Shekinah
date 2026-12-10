#pragma once

#include "shekinah/domain/result.hpp"
#include "shekinah/media/video_playback.hpp"

#include <QRect>

#include <cstddef>
#include <filesystem>

class QMediaPlayer;
class QVideoWidget;
class QWidget;

namespace shekinah::media {

class AudienceVideoOutput final {
public:
    explicit AudienceVideoOutput(QWidget* parent);

    void set_geometry(const QRect& geometry);
    void set_visible(bool visible);
    domain::Status load(const std::filesystem::path& path, bool visible);
    void clear() noexcept;
    void set_paused(bool paused) noexcept;
    void set_decode_policy(VideoDecodePolicy policy) noexcept { decode_policy_ = policy; }

    [[nodiscard]] bool paused() const noexcept { return paused_; }
    [[nodiscard]] bool loaded() const noexcept { return loaded_; }
    [[nodiscard]] VideoPlaybackState state() const noexcept { return state_machine_.state(); }
    [[nodiscard]] VideoDecodePolicy decode_policy() const noexcept { return decode_policy_; }
    [[nodiscard]] std::size_t load_count() const noexcept { return load_count_; }

private:
    QMediaPlayer* player_{nullptr};
    QVideoWidget* widget_{nullptr};
    bool paused_{false};
    bool loaded_{false};
    std::filesystem::path source_path_;
    VideoDecodePolicy decode_policy_{};
    VideoPlaybackStateMachine state_machine_;
    std::size_t load_count_{0};
};

}  // namespace shekinah::media
