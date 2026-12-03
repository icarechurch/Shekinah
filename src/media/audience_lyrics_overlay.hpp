#pragma once

#include "shekinah/media/slide_renderer.hpp"
#include "shekinah/media/render_metrics.hpp"
#include "shekinah/media/transition.hpp"

#include <QWidget>

#include <chrono>

class QPaintEvent;
class QTimer;

namespace shekinah::media {

class AudienceLyricsOverlay final : public QWidget {
public:
    explicit AudienceLyricsOverlay(QWidget* parent);
    ~AudienceLyricsOverlay() override;

    void set_text(QString text, domain::SlideTextStyle text_style = {});
    void clear() noexcept;
    void set_transition(TransitionSpec spec) noexcept;
    void set_frame_interval(std::chrono::milliseconds interval) noexcept;

    [[nodiscard]] const QString& text() const noexcept { return current_text_; }
    [[nodiscard]] TransitionSpec transition() const noexcept { return transition_spec_; }
    [[nodiscard]] RenderMetricsSnapshot metrics_snapshot() const { return metrics_.snapshot(); }
    [[nodiscard]] bool transition_active() const noexcept { return transition_.active(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void tick();
    void set_renderer_content(
        SlideRenderer& renderer, const QString& text, const domain::SlideTextStyle& text_style);
    void update_timer_state(bool active) noexcept;

    QTimer* timer_{nullptr};
    TransitionSpec transition_spec_{};
    std::chrono::milliseconds frame_interval_{33};
    TransitionController transition_;
    QString current_text_;
    QString outgoing_text_;
    domain::SlideTextStyle current_text_style_;
    domain::SlideTextStyle outgoing_text_style_;
    SlideRenderer outgoing_renderer_;
    SlideRenderer incoming_renderer_;
    RenderMetrics metrics_;
};

}  // namespace shekinah::media
