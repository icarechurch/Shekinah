#pragma once

#include "shekinah/domain/model.hpp"

#include <QImage>
#include <QRect>
#include <QString>

#include <cstddef>
#include <memory>

class QPainter;

namespace shekinah::media {

class SlideBackgroundRenderer;
class SlideTextRenderer;

enum class SlideTextMode {
    preview,
    audience,
};

struct SlideRenderData {
    QString text;
    QString background_path;
    domain::FitMode background_fit{domain::FitMode::cover};
    bool show_text{true};
    bool checkerboard_fallback{true};
    SlideTextMode text_mode{SlideTextMode::preview};
    QImage background_image;
    domain::SlideTextStyle text_style;
};

struct SlidePaintTransform {
    double opacity{1.0};
    double translation_x{0.0};
    double translation_y{0.0};
    double scale{1.0};
};

class SlideRenderer final {
public:
    SlideRenderer();
    ~SlideRenderer();

    SlideRenderer(const SlideRenderer&) = delete;
    SlideRenderer& operator=(const SlideRenderer&) = delete;
    SlideRenderer(SlideRenderer&&) noexcept;
    SlideRenderer& operator=(SlideRenderer&&) noexcept;

    void set_content(SlideRenderData content);
    void paint(
        QPainter& painter,
        const QRect& viewport,
        const SlidePaintTransform& transform = {});
    void paint_background(
        QPainter& painter,
        const QRect& viewport,
        const SlidePaintTransform& transform = {});
    void paint_lyrics(
        QPainter& painter,
        const QRect& viewport,
        const SlidePaintTransform& transform = {});
    [[nodiscard]] std::size_t text_layer_rebuild_count() const noexcept;

private:
    void paint_layers(
        QPainter& painter,
        const QRect& viewport,
        const SlidePaintTransform& transform,
        bool draw_background,
        bool draw_lyrics);

    SlideRenderData content_;
    std::unique_ptr<SlideBackgroundRenderer> background_;
    std::unique_ptr<SlideTextRenderer> text_;
};

}  // namespace shekinah::media
