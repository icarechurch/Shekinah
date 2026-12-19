#include "program_status_preview.hpp"

#include "program_status_preview_paint.hpp"
#include "shekinah/media/video_thumbnail.hpp"

#include <QPainter>
#include <QPaintEvent>

#include <algorithm>
#include <cmath>
#include <utility>

namespace shekinah::ui {

ProgramSlidePreview::ProgramSlidePreview(QWidget* parent) : QFrame(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setMinimumHeight(96);
}

bool ProgramSlidePreview::hasHeightForWidth() const { return true; }

int ProgramSlidePreview::heightForWidth(int width) const {
    return std::clamp(static_cast<int>(std::lround(static_cast<double>(width) * 9.0 / 16.0)),
                      96,
                      190);
}

void ProgramSlidePreview::set_mode(domain::ProgramMode mode) {
    if (mode_ == mode) {
        return;
    }
    mode_ = mode;
    ++content_revision_;
    update();
}

void ProgramSlidePreview::set_video_active(bool active, QString label) {
    const bool content_changed = video_active_ != active || video_label_ != label;
    video_active_ = active;
    video_label_ = std::move(label);
    if (content_changed) {
        ++content_revision_;
    }
    if (!video_active_) {
        video_frame_ = {};
        sync_renderer();
    }
    update();
}

void ProgramSlidePreview::set_video_frame(QImage frame) {
    video_frame_ = std::move(frame);
    sync_renderer();
    update();
}

QImage ProgramSlidePreview::render_frame(QSize size) {
    const auto source_size = QWidget::size();
    if (size.isEmpty() || source_size.isEmpty()) {
        return {};
    }
    QImage image{size, QImage::Format_ARGB32_Premultiplied};
    image.fill(Qt::transparent);
    QPainter painter{&image};
    painter.scale(static_cast<double>(size.width()) / source_size.width(),
                  static_cast<double>(size.height()) / source_size.height());
    QWidget::render(&painter, QPoint{}, QRegion{}, QWidget::RenderFlags{});
    return image;
}

void ProgramSlidePreview::set_content(QString text,
                                      QString background_path,
                                      domain::FitMode background_fit,
                                      domain::SlideTextStyle text_style) {
    const bool content_changed = text_ != text || background_path_ != background_path ||
                                 background_fit_ != background_fit || text_style_ != text_style;
    const bool path_changed = (background_path_ != background_path);
    text_ = std::move(text);
    background_path_ = std::move(background_path);
    background_fit_ = background_fit;
    text_style_ = std::move(text_style);
    if (content_changed) {
        ++content_revision_;
    }
    if (path_changed && !media::is_video_path(background_path_)) {
        video_frame_ = {};
    }
    sync_renderer();
    if (media::is_video_path(background_path_) && video_frame_.isNull()) {
        const QString requested_path = background_path_;
        media::request_video_thumbnail(
            requested_path.toStdString(), this, [this, requested_path](QImage thumb) {
                if (background_path_ == requested_path && video_frame_.isNull() && !thumb.isNull()) {
                    set_video_frame(std::move(thumb));
                }
            });
    }
    setProperty("slide-text", text_);
    setProperty("slide-background-path", background_path_);
    update();
}

void ProgramSlidePreview::sync_renderer() {
    const QImage active_video =
        (video_active_ || media::is_video_path(background_path_)) ? video_frame_ : QImage{};
    renderer_.set_content(media::SlideRenderData{
        text_,
        background_path_,
        background_fit_,
        true,
        false,
        {},
        active_video,
        text_style_,
    });
}

void ProgramSlidePreview::paintEvent(QPaintEvent*) {
    QPainter painter{this};
    painter.setRenderHint(QPainter::Antialiasing, true);
    paint_program_slide_preview(painter,
                                rect(),
                                mode_,
                                text_,
                                background_path_,
                                video_active_,
                                !video_frame_.isNull(),
                                video_label_,
                                renderer_);
}

QString mode_text(domain::ProgramMode mode) {
    switch (mode) {
    case domain::ProgramMode::cue:
        return QStringLiteral("LIVE");
    case domain::ProgramMode::clear:
        return QStringLiteral("CLEAR");
    case domain::ProgramMode::black:
        return QStringLiteral("BLACK");
    }
    return QStringLiteral("UNKNOWN");
}

QString fit_mode_text(domain::FitMode fit) {
    switch (fit) {
    case domain::FitMode::contain:
        return QStringLiteral("Contain");
    case domain::FitMode::cover:
        return QStringLiteral("Cover");
    case domain::FitMode::stretch:
        return QStringLiteral("Stretch");
    }
    return QStringLiteral("Cover");
}

}  // namespace shekinah::ui
