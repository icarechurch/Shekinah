#pragma once

#include "shekinah/media/slide_renderer.hpp"
#include "shekinah/ui/program_status_widget.hpp"

#include <QFrame>
#include <QImage>
#include <QSize>

#include <cstdint>

class QPaintEvent;

namespace shekinah::ui {

class ProgramSlidePreview final : public QFrame {
public:
    explicit ProgramSlidePreview(QWidget* parent);

    [[nodiscard]] bool hasHeightForWidth() const override;
    [[nodiscard]] int heightForWidth(int width) const override;

    void set_mode(domain::ProgramMode mode);
    void set_video_active(bool active, QString label = {});
    void set_video_frame(QImage frame);
    [[nodiscard]] std::uint64_t content_revision() const noexcept {
        return content_revision_;
    }
    [[nodiscard]] QImage render_frame(QSize size);
    void set_content(QString text,
                     QString background_path,
                     domain::FitMode background_fit,
                     domain::SlideTextStyle text_style = {});

protected:
    void paintEvent(QPaintEvent*) override;

private:
    void sync_renderer();

    domain::ProgramMode mode_{domain::ProgramMode::clear};
    bool video_active_{false};
    QString video_label_;
    QImage video_frame_;
    QString text_;
    QString background_path_;
    domain::FitMode background_fit_{domain::FitMode::cover};
    domain::SlideTextStyle text_style_;
    media::SlideRenderer renderer_;
    std::uint64_t content_revision_{0};
};

[[nodiscard]] QString mode_text(domain::ProgramMode mode);
[[nodiscard]] QString fit_mode_text(domain::FitMode fit);

}  // namespace shekinah::ui
