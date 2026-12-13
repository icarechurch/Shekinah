#include "shekinah/media/audience_output.hpp"

#include "audience_lyrics_overlay.hpp"
#include "audience_video_output.hpp"

#include <QPainter>
#include <QResizeEvent>

namespace shekinah::media {

void AudienceOutput::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter{this};
    const bool show_background = program_.mode == domain::ProgramMode::cue &&
                                 program_.live_cue.has_value() && program_.show_background;
    if (program_.mode == domain::ProgramMode::black) {
        painter.fillRect(rect(), Qt::black);
        return;
    }
    if (!show_background) {
        painter.fillRect(rect(), QColor{QStringLiteral("#101318")});
        return;
    }
    if (video_output_->loaded() && video_output_->has_frame()) {
        if (video_output_->fit_mode() == domain::FitMode::contain) {
            painter.fillRect(rect(), Qt::black);
        }
        video_renderer_.paint_background(painter, rect());
        return;
    }
    if (slide_background_image_.isNull() && !hold_background_image_.isNull()) {
        hold_renderer_.paint_background(painter, rect());
        return;
    }
    slide_renderer_.paint_background(painter, rect());
}

void AudienceOutput::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    lyrics_overlay_->setGeometry(rect());
    lyrics_overlay_->raise();
}

void AudienceOutput::update_slide_renderer() {
    slide_renderer_.set_content(SlideRenderData{
        {},
        slide_background_path_,
        slide_background_fit_,
        false,
        false,
        SlideTextMode::audience,
        slide_background_image_,
        {},
    });
}

void AudienceOutput::update_hold_renderer() {
    hold_renderer_.set_content(SlideRenderData{
        {},
        {},
        hold_background_fit_,
        false,
        false,
        SlideTextMode::audience,
        hold_background_image_,
        {},
    });
}

void AudienceOutput::update_video_renderer(const QImage& frame) {
    video_renderer_.set_content(SlideRenderData{
        {},
        {},
        video_output_->fit_mode(),
        false,
        false,
        SlideTextMode::audience,
        frame,
        {},
    });
}

void AudienceOutput::clear_hold_frame() noexcept {
    if (hold_background_image_.isNull()) {
        return;
    }
    hold_background_image_ = {};
    update_hold_renderer();
}

}  // namespace shekinah::media
