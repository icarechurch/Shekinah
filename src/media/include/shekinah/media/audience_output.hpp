#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"
#include "shekinah/media/slide_renderer.hpp"
#include "shekinah/media/performance_profile.hpp"
#include "shekinah/media/render_metrics.hpp"
#include "shekinah/media/transition.hpp"

#include <QElapsedTimer>
#include <QImage>
#include <QWidget>
#include <QString>

#include <filesystem>
#include <chrono>
#include <functional>
#include <memory>
#include <optional>

class QScreen;

namespace shekinah::media {

enum class OutputMode { hidden, movable, fullscreen };

class AudienceVideoOutput;
class AudienceLyricsOverlay;

class AudienceOutput final : public QWidget {
public:
    explicit AudienceOutput(QWidget* parent = nullptr);
    ~AudienceOutput() override;

    void show_fullscreen(QScreen* screen);
    void show_movable();
    void present(const domain::ProgramState& program);
    void set_live_text(QString text, domain::SlideTextStyle text_style = {});
    void set_lyrics_transition(TransitionSpec spec) noexcept;
    void set_lyrics_transition_override(std::optional<TransitionSpec> spec) noexcept;
    void set_lyrics_frame_interval(std::chrono::milliseconds interval) noexcept;
    void set_performance_profile(PerformanceProfile profile) noexcept;
    void set_video_paused(bool paused) noexcept;
    domain::Status load_slide_image(
        const std::filesystem::path& path,
        domain::FitMode background_fit = domain::FitMode::cover);
    void clear_slide_image() noexcept;
    domain::Status load_loop_video(
        const std::filesystem::path& path,
        domain::FitMode background_fit = domain::FitMode::cover);
    void clear_loop_video();
    void set_video_preview_callback(std::function<void(QImage)> callback);

    [[nodiscard]] OutputMode mode() const noexcept { return mode_; }
    [[nodiscard]] const domain::ProgramState& program() const noexcept { return program_; }
    [[nodiscard]] bool video_paused() const noexcept;
    [[nodiscard]] std::size_t video_load_count() const noexcept;
    [[nodiscard]] bool lyrics_transition_active() const noexcept;
    [[nodiscard]] RenderMetricsSnapshot render_metrics() const;
    [[nodiscard]] const PerformanceProfile& performance_profile() const noexcept {
        return performance_profile_;
    }
    [[nodiscard]] bool slide_image_loaded() const noexcept { return slide_image_loaded_; }
    [[nodiscard]] bool loop_video_loaded() const noexcept;
    [[nodiscard]] const QString& live_text() const noexcept { return live_text_; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void update_slide_renderer();
    void update_hold_renderer();
    void update_video_renderer(const QImage& frame);
    void clear_hold_frame() noexcept;

    OutputMode mode_{OutputMode::hidden};
    domain::ProgramState program_{};
    bool presented_{false};
    bool slide_image_loaded_{false};
    QString live_text_;
    QString slide_background_path_;
    QImage slide_background_image_;
    domain::FitMode slide_background_fit_{domain::FitMode::cover};
    QImage hold_background_image_;
    domain::FitMode hold_background_fit_{domain::FitMode::cover};
    SlideRenderer slide_renderer_;
    SlideRenderer hold_renderer_;
    SlideRenderer video_renderer_;
    std::unique_ptr<AudienceVideoOutput> video_output_;
    std::unique_ptr<AudienceLyricsOverlay> lyrics_overlay_;
    PerformanceProfile performance_profile_{};
    TransitionSpec configured_lyrics_transition_{};
    std::optional<TransitionSpec> lyrics_transition_override_;
    std::function<void(QImage)> video_preview_callback_;
    QElapsedTimer video_preview_timer_;
};

}  // namespace shekinah::media
