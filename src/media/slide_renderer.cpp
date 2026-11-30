#include "shekinah/media/slide_renderer.hpp"

#include "slide_renderer_background.hpp"
#include "slide_renderer_text.hpp"

#include <QPainter>

#include <utility>

namespace shekinah::media {

SlideRenderer::SlideRenderer()
    : background_(std::make_unique<SlideBackgroundRenderer>()),
      text_(std::make_unique<SlideTextRenderer>()) {}

SlideRenderer::~SlideRenderer() = default;

SlideRenderer::SlideRenderer(SlideRenderer&&) noexcept = default;

SlideRenderer& SlideRenderer::operator=(SlideRenderer&&) noexcept = default;

std::size_t SlideRenderer::text_layer_rebuild_count() const noexcept {
    return text_->layer_rebuild_count();
}

void SlideRenderer::set_content(SlideRenderData content) {
    content_ = std::move(content);
    background_->set_content(
        content_.background_path,
        content_.background_image,
        content_.background_fit,
        content_.checkerboard_fallback);
    text_->set_content(
        content_.text, content_.show_text, content_.text_mode == SlideTextMode::audience);
}

void SlideRenderer::paint(
    QPainter& painter, const QRect& viewport, const SlidePaintTransform& transform) {
    if (viewport.isEmpty() || transform.opacity <= 0.0 || transform.scale <= 0.0) {
        return;
    }

    painter.save();
    painter.setClipRect(viewport);
    painter.setOpacity(transform.opacity);
    const QPointF center = viewport.center();
    painter.translate(center);
    painter.scale(transform.scale, transform.scale);
    painter.translate(-center);
    painter.translate(transform.translation_x, transform.translation_y);
    background_->paint(painter, viewport);
    text_->paint(painter, viewport);
    painter.restore();
}

}  // namespace shekinah::media
