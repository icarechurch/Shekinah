#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"
#include "shekinah/media/video_playback.hpp"

#include <QImage>
#include <QVideoFrame>

#include <cstddef>
#include <filesystem>
#include <functional>

class QMediaPlayer;
class QObject;
class QVideoSink;

namespace shekinah::media {

class AudienceVideoOutput final {
public:
    explicit AudienceVideoOutput(QObject* parent);

    void set_fit_mode(domain::FitMode fit) noexcept;
    void set_frame_updated_callback(std::function<void(const QImage&, bool first_frame)> callback);
    domain::Status load(const std::filesystem::path& path,
                        domain::FitMode fit = domain::FitMode::cover);
    void clear() noexcept;
    void set_paused(bool paused) noexcept;
    void set_decode_policy(VideoDecodePolicy policy) noexcept { decode_policy_ = policy; }

    [[nodiscard]] bool paused() const noexcept { return paused_; }
    [[nodiscard]] bool loaded() const noexcept { return loaded_; }
    [[nodiscard]] bool has_frame() const noexcept { return !current_frame_.isNull(); }
    [[nodiscard]] const QImage& current_frame() const noexcept { return current_frame_; }
    [[nodiscard]] domain::FitMode fit_mode() const noexcept { return fit_mode_; }
    [[nodiscard]] VideoPlaybackState state() const noexcept { return state_machine_.state(); }
    [[nodiscard]] VideoDecodePolicy decode_policy() const noexcept { return decode_policy_; }
    [[nodiscard]] std::size_t load_count() const noexcept { return load_count_; }

private:
    QMediaPlayer* player_{nullptr};
    QVideoSink* sink_{nullptr};
    bool paused_{false};
    bool loaded_{false};
    bool awaiting_first_frame_{false};
    bool suppress_restart_{false};
    std::filesystem::path source_path_;
    QImage current_frame_;
    domain::FitMode fit_mode_{domain::FitMode::cover};
    VideoDecodePolicy decode_policy_{};
    VideoPlaybackStateMachine state_machine_;
    std::size_t load_count_{0};
    std::function<void(const QImage&, bool first_frame)> on_frame_updated_;
};

}  // namespace shekinah::media
