#pragma once

#include "shekinah/domain/model.hpp"

#include <QImage>
#include <QRect>
#include <QString>

#include <memory>
#include <string>

class QPainter;

namespace shekinah::media {

class SlideBackgroundRenderer final {
public:
    void set_content(
        QString path, QImage image, domain::FitMode fit, bool checkerboard_fallback);
    void paint(QPainter& painter, const QRect& viewport);

private:
    [[nodiscard]] std::shared_ptr<const QImage> ensure_image(const QRect& viewport);
    [[nodiscard]] std::string cache_key(const QSize& viewport_size) const;

    QString path_;
    domain::FitMode fit_{domain::FitMode::cover};
    bool checkerboard_fallback_{true};
    QImage image_;
    QSize image_viewport_;
    bool image_preloaded_{false};
    bool image_decode_failed_{false};
};

}  // namespace shekinah::media
