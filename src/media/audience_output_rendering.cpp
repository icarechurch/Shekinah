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
    switch (program_.mode) {
    case domain::ProgramMode::black:
        painter.fillRect(rect(), Qt::black);
        return;
    case domain::ProgramMode::cue:
        if (show_background) {
            slide_renderer_.paint_background(painter, rect());
        } else {
            painter.fillRect(rect(), QColor{QStringLiteral("#101318")});
        }
        return;
    case domain::ProgramMode::clear:
        if (show_background) {
            slide_renderer_.paint_background(painter, rect());
        } else {
            painter.fillRect(rect(), QColor{QStringLiteral("#101318")});
        }
        return;
    }

    painter.fillRect(rect(), QColor{QStringLiteral("#101318")});
}

void AudienceOutput::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    video_output_->set_geometry(rect());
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

}  // namespace shekinah::media
