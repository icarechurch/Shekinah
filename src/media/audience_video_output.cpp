#include "audience_video_output.hpp"

#include <QMediaPlayer>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoSink>

#include <utility>

namespace shekinah::media {
namespace {

bool paths_match(const std::filesystem::path& lhs, const std::filesystem::path& rhs) {
    if (lhs == rhs) {
        return true;
    }
    if (lhs.empty() || rhs.empty()) {
        return false;
    }
    std::error_code error;
    return std::filesystem::equivalent(lhs, rhs, error);
}

}  // namespace

AudienceVideoOutput::AudienceVideoOutput(QObject* parent) {
    player_ = new QMediaPlayer{parent};
    player_->setLoops(QMediaPlayer::Infinite);
    sink_ = new QVideoSink{parent};
    player_->setVideoOutput(sink_);

    QObject::connect(sink_, &QVideoSink::videoFrameChanged, [this](const QVideoFrame& frame) {
        if (!frame.isValid() || !loaded_ || suppress_restart_) {
            return;
        }
        QImage image = frame.toImage();
        if (image.isNull()) {
            return;
        }
        const bool first_frame = awaiting_first_frame_;
        awaiting_first_frame_ = false;
        current_frame_ = std::move(image);
        if (on_frame_updated_) {
            on_frame_updated_(current_frame_, first_frame);
        }
    });

    QObject::connect(player_, &QMediaPlayer::mediaStatusChanged,
                     [this](QMediaPlayer::MediaStatus status) {
                         if (!loaded_ || suppress_restart_) {
                             return;
                         }
                         if (status == QMediaPlayer::EndOfMedia && !paused_) {
                             player_->setLoops(QMediaPlayer::Infinite);
                             player_->setPosition(0);
                             player_->play();
                         }
                     });

    QObject::connect(player_, &QMediaPlayer::playbackStateChanged,
                     [this](QMediaPlayer::PlaybackState state) {
                         if (state == QMediaPlayer::PlayingState) {
                             state_machine_.report_playing();
                         } else if (state == QMediaPlayer::PausedState) {
                             state_machine_.request_pause();
                         } else if (state == QMediaPlayer::StoppedState && loaded_ && !paused_ &&
                                    !suppress_restart_) {
                             const auto status = player_->mediaStatus();
                             if (status == QMediaPlayer::LoadedMedia ||
                                 status == QMediaPlayer::BufferedMedia ||
                                 status == QMediaPlayer::EndOfMedia) {
                                 player_->setLoops(QMediaPlayer::Infinite);
                                 player_->setPosition(0);
                                 player_->play();
                             }
                         }
                     });

    QObject::connect(player_, &QMediaPlayer::errorOccurred, [this](QMediaPlayer::Error) {
        state_machine_.report_error();
    });
}

void AudienceVideoOutput::set_fit_mode(domain::FitMode fit) noexcept {
    fit_mode_ = fit;
}

void AudienceVideoOutput::set_frame_updated_callback(
    std::function<void(const QImage&, bool first_frame)> callback) {
    on_frame_updated_ = std::move(callback);
}

domain::Status AudienceVideoOutput::load(const std::filesystem::path& path, domain::FitMode fit) {
    if (!std::filesystem::is_regular_file(path)) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "loop-video path is not a file"});
    }
    set_fit_mode(fit);
    if (loaded_ && paths_match(source_path_, path)) {
        if (!paused_ && player_->playbackState() != QMediaPlayer::PlayingState) {
            player_->setLoops(QMediaPlayer::Infinite);
            player_->play();
        }
        return domain::success();
    }

    suppress_restart_ = true;
    player_->stop();
    suppress_restart_ = false;

    state_machine_.request_load();
    ++load_count_;
    player_->setLoops(QMediaPlayer::Infinite);
    player_->setSource(QUrl::fromLocalFile(QString::fromStdString(path.string())));
    source_path_ = path;
    loaded_ = true;
    paused_ = false;
    awaiting_first_frame_ = true;
    player_->play();
    return domain::success();
}

void AudienceVideoOutput::clear() noexcept {
    suppress_restart_ = true;
    awaiting_first_frame_ = false;
    player_->stop();
    player_->setSource(QUrl{});
    current_frame_ = {};
    loaded_ = false;
    paused_ = false;
    source_path_.clear();
    state_machine_.clear();
    suppress_restart_ = false;
}

void AudienceVideoOutput::set_paused(bool paused) noexcept {
    paused_ = paused;
    if (player_ == nullptr || !loaded_) {
        return;
    }
    if (paused_) {
        player_->pause();
        state_machine_.request_pause();
    } else {
        player_->setLoops(QMediaPlayer::Infinite);
        player_->play();
        state_machine_.request_play();
    }
}

}  // namespace shekinah::media
