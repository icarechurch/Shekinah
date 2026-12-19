#include "shekinah/ui/program_status_widget.hpp"

#include "program_status_preview.hpp"

#include <QLabel>

#include <utility>

namespace shekinah::ui {

void ProgramStatusWidget::set_program_title(QString title) {
    const auto trimmed = title.trimmed();
    set_slide_preview(trimmed.isEmpty() ? QStringLiteral("No cue live") : trimmed);
}

void ProgramStatusWidget::set_slide_preview(QString text,
                                            QString background_path,
                                            domain::FitMode background_fit,
                                            domain::SlideTextStyle text_style) {
    auto* preview = static_cast<ProgramSlidePreview*>(slide_preview_);
    preview->set_content(
        std::move(text), std::move(background_path), background_fit, std::move(text_style));
}

void ProgramStatusWidget::set_video_preview_frame(QImage frame) {
    auto* preview = static_cast<ProgramSlidePreview*>(slide_preview_);
    preview->set_video_frame(std::move(frame));
}

QImage ProgramStatusWidget::render_program_preview(QSize size) {
    auto* preview = static_cast<ProgramSlidePreview*>(slide_preview_);
    return preview->render_frame(size);
}

std::uint64_t ProgramStatusWidget::program_preview_revision() const noexcept {
    const auto* preview = static_cast<const ProgramSlidePreview*>(slide_preview_);
    return preview->content_revision();
}

void ProgramStatusWidget::set_program(const domain::ProgramState& program) {
    current_program_ = program;
    auto* preview = static_cast<ProgramSlidePreview*>(slide_preview_);
    preview->set_mode(program.mode);
    mode_label_->setText(mode_text(program.mode));
    cue_label_->setText(program.live_cue.has_value()
                            ? QString::fromStdString(program.live_cue->cue.value)
                            : QStringLiteral("No cue live"));
    if (!program.live_cue.has_value()) {
        set_slide_preview({});
        live_details_ = {};
        set_live_details(live_details_);
    }
    update_status_chrome();
}

}  // namespace shekinah::ui
