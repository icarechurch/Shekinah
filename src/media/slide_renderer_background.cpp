#include "slide_renderer_background.hpp"

#include "audience_output_shared_resources.hpp"
#include "shekinah/media/video_thumbnail.hpp"

#include <QImageReader>
#include <QPainter>

#include <algorithm>
#include <utility>

namespace shekinah::media {

void SlideBackgroundRenderer::set_content(
    QString path, QImage image, domain::FitMode fit, bool checkerboard_fallback) {
    path_ = std::move(path);
    fit_ = fit;
    checkerboard_fallback_ = checkerboard_fallback;
    image_ = std::move(image);
    image_viewport_ = {};
    image_preloaded_ = !image_.isNull();
    image_decode_failed_ = false;
}

void SlideBackgroundRenderer::paint(QPainter& painter, const QRect& viewport) {
    if (viewport.isEmpty()) {
        return;
    }

    const auto image = image_preloaded_ ? std::shared_ptr<const QImage>{} : ensure_image(viewport);
    const QImage* image_to_draw = image_preloaded_ ? &image_ : image.get();
    if (image_to_draw != nullptr && !image_to_draw->isNull()) {
        if (fit_ == domain::FitMode::stretch) {
            painter.drawImage(viewport, *image_to_draw);
        } else {
            QSize draw_size = image_to_draw->size();
            draw_size.scale(
                viewport.size(),
                fit_ == domain::FitMode::contain
                    ? Qt::KeepAspectRatio
                    : Qt::KeepAspectRatioByExpanding);
            const QRect draw_rect{
                viewport.center() - QPoint{draw_size.width() / 2, draw_size.height() / 2},
                draw_size};
            painter.drawImage(draw_rect, *image_to_draw);
        }
    } else if (checkerboard_fallback_ && !is_video_path(path_)) {
        constexpr int tile_size = 16;
        for (int y = viewport.top(); y <= viewport.bottom(); y += tile_size) {
            for (int x = viewport.left(); x <= viewport.right(); x += tile_size) {
                const auto tile = ((x - viewport.left()) / tile_size +
                                   (y - viewport.top()) / tile_size) % 2;
                painter.fillRect(
                    QRect{x, y, tile_size, tile_size},
                    tile == 0 ? QColor{QStringLiteral("#111111")}
                              : QColor{QStringLiteral("#282828")});
            }
        }
    } else {
        painter.fillRect(viewport, QColor{QStringLiteral("#182337")});
    }
}

std::shared_ptr<const QImage> SlideBackgroundRenderer::ensure_image(const QRect& viewport) {
    if (image_preloaded_) {
        return {};
    }
    if (path_.isEmpty()) {
        return {};
    }
    if (is_video_path(path_)) {
        return find_shared_slide_image(video_thumbnail_cache_key(path_.toStdString()));
    }

    const auto key = cache_key(viewport.size());
    if (const auto cached = find_shared_slide_image(key); cached) {
        return cached;
    }
    if (image_decode_failed_ && image_viewport_ == viewport.size()) {
        return {};
    }
    image_viewport_ = viewport.size();

    QImageReader reader{path_};
    reader.setAutoTransform(true);
    QSize decoded_size = viewport.size();
    const auto source_size = reader.size();
    if (source_size.isValid() && fit_ != domain::FitMode::stretch) {
        decoded_size = source_size;
        decoded_size.scale(
            viewport.size(),
            fit_ == domain::FitMode::contain
                ? Qt::KeepAspectRatio
                : Qt::KeepAspectRatioByExpanding);
    }
    reader.setScaledSize(decoded_size);
    auto image = reader.read();
    if (image.isNull()) {
        image_decode_failed_ = true;
        return {};
    }
    image_decode_failed_ = false;
    cache_shared_slide_image(key, image);
    if (const auto cached = find_shared_slide_image(key); cached) {
        return cached;
    }
    return std::make_shared<const QImage>(std::move(image));
}

std::string SlideBackgroundRenderer::cache_key(const QSize& viewport_size) const {
    return QStringLiteral("preview|%1|%2|%3|%4")
        .arg(path_)
        .arg(viewport_size.width())
        .arg(viewport_size.height())
        .arg(static_cast<int>(fit_))
        .toStdString();
}

}  // namespace shekinah::media
