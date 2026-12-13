#include "shekinah/media/audience_output.hpp"

#include "audience_lyrics_overlay.hpp"
#include "audience_output_shared_resources.hpp"
#include "audience_video_output.hpp"

#include <QGuiApplication>
#include <QScreen>

#include <utility>

namespace shekinah::media {

AudienceOutput::AudienceOutput(QWidget* parent) : QWidget(parent) {
    setWindowTitle(QStringLiteral("Shekinah Audience Output"));
    setAttribute(Qt::WA_OpaquePaintEvent);
    resize(1280, 720);
    video_output_ = std::make_unique<AudienceVideoOutput>(this);
    video_output_->set_frame_updated_callback([this](const QImage& frame, bool first_frame) {
        if (first_frame) {
            clear_hold_frame();
        }
        update_video_renderer(frame);
        if (lyrics_overlay_ != nullptr) {
            lyrics_overlay_->raise();
        }
        update();
        if (video_preview_callback_ &&
            (first_frame || !video_preview_timer_.isValid() ||
             video_preview_timer_.elapsed() >= 66)) {
            video_preview_timer_.restart();
            video_preview_callback_(
                frame.scaled(320, 180, Qt::KeepAspectRatio, Qt::FastTransformation));
        }
    });
    lyrics_overlay_ = std::make_unique<AudienceLyricsOverlay>(this);
    lyrics_overlay_->set_frame_interval(performance_profile_.frame_interval());
    lyrics_overlay_->setGeometry(rect());
    lyrics_overlay_->raise();
    update_slide_renderer();
    update_hold_renderer();
    update_video_renderer({});
}

AudienceOutput::~AudienceOutput() = default;

bool AudienceOutput::video_paused() const noexcept {
    return video_output_->paused();
}

std::size_t AudienceOutput::video_load_count() const noexcept {
    return video_output_->load_count();
}

bool AudienceOutput::lyrics_transition_active() const noexcept {
    return lyrics_overlay_->transition_active();
}

RenderMetricsSnapshot AudienceOutput::render_metrics() const {
    return lyrics_overlay_->metrics_snapshot();
}

bool AudienceOutput::loop_video_loaded() const noexcept {
    return video_output_->loaded();
}

void AudienceOutput::show_fullscreen(QScreen* screen) {
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen == nullptr) {
        return;
    }
    setWindowFlag(Qt::Window, true);
    setGeometry(screen->geometry());
    mode_ = OutputMode::fullscreen;
    showFullScreen();
}

void AudienceOutput::show_movable() {
    setWindowFlag(Qt::Window, true);
    mode_ = OutputMode::movable;
    showNormal();
}

void AudienceOutput::present(const domain::ProgramState& program) {
    if (presented_ && program_ == program) {
        return;
    }
    program_ = program;
    presented_ = true;
    if (program_.mode == domain::ProgramMode::black || !program_.live_cue.has_value()) {
        clear_hold_frame();
        live_text_.clear();
        lyrics_overlay_->clear();
        lyrics_overlay_->setVisible(false);
        slide_background_path_.clear();
        slide_background_image_ = {};
        update_slide_renderer();
    } else {
        if (!(program_.mode == domain::ProgramMode::cue && program_.show_background)) {
            clear_hold_frame();
            video_output_->clear();
            update_video_renderer({});
            clear_slide_image();
        }

        if (program_.show_text) {
            lyrics_overlay_->setVisible(true);
            lyrics_overlay_->raise();
        } else {
            live_text_.clear();
            lyrics_overlay_->clear();
            lyrics_overlay_->setVisible(false);
        }
    }
    update();
}

void AudienceOutput::set_video_preview_callback(std::function<void(QImage)> callback) {
    video_preview_callback_ = std::move(callback);
    if (video_preview_callback_ && video_output_->loaded() && video_output_->has_frame()) {
        video_preview_callback_(video_output_->current_frame().scaled(
            320, 180, Qt::KeepAspectRatio, Qt::FastTransformation));
    }
}

void AudienceOutput::set_live_text(QString text, domain::SlideTextStyle text_style) {
    live_text_ = std::move(text);
    lyrics_overlay_->set_text(live_text_, std::move(text_style));
    update();
}

void AudienceOutput::set_lyrics_transition(TransitionSpec spec) noexcept {
    configured_lyrics_transition_ = spec;
    if (!lyrics_transition_override_.has_value()) {
        lyrics_overlay_->set_transition(configured_lyrics_transition_);
    }
}

void AudienceOutput::set_lyrics_transition_override(std::optional<TransitionSpec> spec) noexcept {
    lyrics_transition_override_ = std::move(spec);
    lyrics_overlay_->set_transition(lyrics_transition_override_.value_or(configured_lyrics_transition_));
}

void AudienceOutput::set_lyrics_frame_interval(std::chrono::milliseconds interval) noexcept {
    lyrics_overlay_->set_frame_interval(interval);
}

void AudienceOutput::set_performance_profile(PerformanceProfile profile) noexcept {
    performance_profile_ = profile;
    set_shared_slide_image_cache_limit(performance_profile_.image_cache_bytes);
    lyrics_overlay_->set_frame_interval(performance_profile_.frame_interval());
}

void AudienceOutput::set_video_paused(bool paused) noexcept {
    video_output_->set_paused(paused);
}

}  // namespace shekinah::media
