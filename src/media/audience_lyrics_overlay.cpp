#include "audience_lyrics_overlay.hpp"

#include "shekinah/media/transition_effects.hpp"

#include <QPaintEvent>
#include <QPainter>
#include <QTimer>

#include <algorithm>
#include <utility>

namespace shekinah::media {

AudienceLyricsOverlay::AudienceLyricsOverlay(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);

    timer_ = new QTimer{this};
    timer_->setTimerType(Qt::PreciseTimer);
    QObject::connect(timer_, &QTimer::timeout, this, [this] { tick(); });
    set_renderer_content(outgoing_renderer_, {}, {});
    set_renderer_content(incoming_renderer_, {}, {});
}

AudienceLyricsOverlay::~AudienceLyricsOverlay() = default;

void AudienceLyricsOverlay::set_text(QString text, domain::SlideTextStyle text_style) {
    // A cue change can reuse the same lyric text. Keep the empty-state update
    // idempotent, but let non-empty cue content enter with its selected effect.
    if (text == current_text_ && text.isEmpty()) {
        return;
    }

    const auto now = TransitionController::Clock::now();
    const bool animate = transition_spec_.type != TransitionType::instant_cut &&
                         transition_spec_.duration.count() > 0;
    if (animate) {
        outgoing_text_ = current_text_;
        outgoing_text_style_ = current_text_style_;
        set_renderer_content(outgoing_renderer_, outgoing_text_, outgoing_text_style_);
        transition_.start(transition_spec_, now);
    } else {
        outgoing_text_.clear();
        outgoing_text_style_ = {};
        set_renderer_content(outgoing_renderer_, {}, outgoing_text_style_);
        transition_.cancel();
    }

    current_text_ = std::move(text);
    current_text_style_ = std::move(text_style);
    set_renderer_content(incoming_renderer_, current_text_, current_text_style_);
    update_timer_state(animate);
    update();
}

void AudienceLyricsOverlay::clear() noexcept {
    transition_.cancel();
    current_text_.clear();
    outgoing_text_.clear();
    current_text_style_ = {};
    outgoing_text_style_ = {};
    set_renderer_content(outgoing_renderer_, {}, outgoing_text_style_);
    set_renderer_content(incoming_renderer_, {}, current_text_style_);
    update_timer_state(false);
    update();
}

void AudienceLyricsOverlay::set_transition(TransitionSpec spec) noexcept {
    transition_spec_ = spec;
}

void AudienceLyricsOverlay::set_frame_interval(std::chrono::milliseconds interval) noexcept {
    frame_interval_ = std::max(std::chrono::milliseconds{1}, interval);
    if (timer_->isActive()) {
        timer_->start(static_cast<int>(frame_interval_.count()));
    }
}

void AudienceLyricsOverlay::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    const auto frame_started = TransitionController::Clock::now();
    QPainter painter{this};
    const auto sample = transition_.sample(TransitionController::Clock::now());
    const auto frame = transition_frame(
        sample.type,
        sample.progress,
        static_cast<double>(width()),
        static_cast<double>(height()));

    const auto to_transform = [](const TransitionLayer& layer) {
        return SlidePaintTransform{
            layer.opacity,
            layer.translation_x,
            layer.translation_y,
            layer.scale,
        };
    };
    if (sample.active && !outgoing_text_.isEmpty()) {
        outgoing_renderer_.paint_lyrics(painter, rect(), to_transform(frame.outgoing));
    }
    incoming_renderer_.paint_lyrics(painter, rect(), to_transform(frame.incoming));
    metrics_.record_frame(
        std::chrono::duration<double, std::milli>{
            TransitionController::Clock::now() - frame_started}
            .count(),
        false);
}

void AudienceLyricsOverlay::tick() {
    const auto sample = transition_.sample(TransitionController::Clock::now());
    if (!sample.active) {
        transition_.complete();
        outgoing_text_.clear();
        outgoing_text_style_ = {};
        set_renderer_content(outgoing_renderer_, {}, outgoing_text_style_);
        update_timer_state(false);
    }
    update();
}

void AudienceLyricsOverlay::set_renderer_content(
    SlideRenderer& renderer,
    const QString& text,
    const domain::SlideTextStyle& text_style) {
    renderer.set_content(SlideRenderData{
        text,
        {},
        domain::FitMode::cover,
        true,
        false,
        SlideTextMode::audience,
        {},
        text_style,
    });
}

void AudienceLyricsOverlay::update_timer_state(bool active) noexcept {
    if (active) {
        timer_->start(static_cast<int>(frame_interval_.count()));
    } else {
        timer_->stop();
    }
}

}  // namespace shekinah::media
