#pragma once

#include "shekinah/domain/model.hpp"

#include <QPointF>
#include <QRect>
#include <QImage>
#include <QString>

#include <memory>
#include <cstddef>

class QPainter;
class QTextLayout;

namespace shekinah::media {

class SlideTextRenderer final {
public:
    void set_content(
        QString text, domain::SlideTextStyle text_style, bool show_text, bool cache_layer);
    void paint(QPainter& painter, const QRect& viewport);
    [[nodiscard]] std::size_t layer_rebuild_count() const noexcept { return layer_rebuild_count_; }

private:
    void ensure_text_layout();
    void ensure_text_layer(const QRect& viewport);

    QString text_;
    domain::SlideTextStyle text_style_;
    bool show_text_{true};
    std::shared_ptr<QTextLayout> text_layout_;
    QPointF text_draw_origin_;
    bool text_fits_height_{true};
    bool text_layout_ready_{false};
    bool cache_layer_{false};
    QImage text_layer_;
    QSize text_layer_stage_size_;
    bool text_layer_ready_{false};
    std::size_t layer_rebuild_count_{0};
};

}  // namespace shekinah::media
