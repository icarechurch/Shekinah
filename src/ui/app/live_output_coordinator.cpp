#include "live_output_coordinator.hpp"

#include "shekinah/media/audience_output.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"

#include <algorithm>
#include <chrono>
#include <optional>
#include <utility>

namespace shekinah::ui::main_window_internal {
namespace {

media::TransitionType to_media_transition(domain::LyricsTransitionType type) noexcept {
    switch (type) {
    case domain::LyricsTransitionType::fade:
        return media::TransitionType::fade;
    case domain::LyricsTransitionType::crossfade:
        return media::TransitionType::crossfade;
    case domain::LyricsTransitionType::slide_left:
        return media::TransitionType::slide_left;
    case domain::LyricsTransitionType::slide_right:
        return media::TransitionType::slide_right;
    case domain::LyricsTransitionType::slide_up:
        return media::TransitionType::slide_up;
    case domain::LyricsTransitionType::slide_down:
        return media::TransitionType::slide_down;
    case domain::LyricsTransitionType::scale_in:
        return media::TransitionType::scale_in;
    case domain::LyricsTransitionType::scale_out:
        return media::TransitionType::scale_out;
    case domain::LyricsTransitionType::instant_cut:
        return media::TransitionType::instant_cut;
    }
    return media::TransitionType::instant_cut;
}

media::TransitionSpec to_media_transition(const domain::LyricsTransition& transition) noexcept {
    return media::TransitionSpec{
        to_media_transition(transition.type),
        std::chrono::milliseconds{std::max(0, transition.duration_ms)},
    };
}

}  // namespace

LiveOutputCoordinator::LiveOutputCoordinator(OperatorPage& operator_page) noexcept
    : operator_page_(operator_page) {}

void LiveOutputCoordinator::set_audience_output(media::AudienceOutput* audience_output) noexcept {
    audience_output_ = audience_output;
}

void LiveOutputCoordinator::clear_preview() const {
    operator_page_.program_status()->set_slide_preview({});
    operator_page_.program_status()->set_live_details({});
}

void LiveOutputCoordinator::clear_output() const {
    clear_preview();
    if (audience_output_ != nullptr) {
        audience_output_->set_lyrics_transition_override(std::nullopt);
        audience_output_->set_live_text({});
        audience_output_->clear_slide_image();
        audience_output_->clear_loop_video();
    }
}

void LiveOutputCoordinator::present(const LiveMediaSnapshot& snapshot,
                                    QString preview_text,
                                    LiveSlideDetails details,
                                    bool show_background,
                                    bool show_text,
                                    bool media_admitted) const {
    const auto& presented = snapshot.presentation;
    const auto visible_text = show_text ? preview_text : QString{};
    if (audience_output_ != nullptr) {
        audience_output_->set_lyrics_transition_override(
            presented.lyrics_transition.has_value()
                ? std::optional<media::TransitionSpec>{
                      to_media_transition(*presented.lyrics_transition)}
                : std::nullopt);
        audience_output_->set_live_text(visible_text, presented.text_style);
    }

    if (!show_background) {
        operator_page_.program_status()->set_slide_preview(
            visible_text, {}, domain::FitMode::cover, presented.text_style);
        operator_page_.program_status()->set_live_details(std::move(details));
        if (audience_output_ != nullptr) {
            audience_output_->clear_slide_image();
            audience_output_->clear_loop_video();
        }
        return;
    }

    if (!presented.background_asset.has_value()) {
        operator_page_.program_status()->set_slide_preview(
            visible_text, {}, domain::FitMode::cover, presented.text_style);
        operator_page_.program_status()->set_live_details(std::move(details));
        if (audience_output_ != nullptr) {
            audience_output_->clear_slide_image();
            audience_output_->clear_loop_video();
        }
        return;
    }
    if (!snapshot.asset.has_value()) {
        operator_page_.program_status()->set_slide_preview(
            std::move(preview_text), {}, domain::FitMode::cover, presented.text_style);
        operator_page_.program_status()->set_live_details(std::move(details));
        return;
    }

    const auto& asset = *snapshot.asset;
    const auto& path = snapshot.asset_path;
    if (!show_text && audience_output_ != nullptr &&
        ((asset.kind == domain::AssetKind::image && audience_output_->slide_image_loaded()) ||
         (asset.kind == domain::AssetKind::video && audience_output_->loop_video_loaded()))) {
        operator_page_.program_status()->set_slide_preview(
            visible_text,
            asset.kind == domain::AssetKind::image
                ? QString::fromStdString(path.string())
                : QString{},
            presented.background_fit,
            presented.text_style);
        operator_page_.program_status()->set_live_details(std::move(details));
        return;
    }
    if (asset.kind == domain::AssetKind::image) {
        operator_page_.program_status()->set_slide_preview(
            visible_text,
            QString::fromStdString(path.string()),
            presented.background_fit,
            presented.text_style);
        operator_page_.program_status()->set_live_details(std::move(details));
        if (audience_output_ != nullptr) {
            audience_output_->clear_loop_video();
            audience_output_->load_slide_image(path, presented.background_fit);
        }
    } else {
        operator_page_.program_status()->set_slide_preview(
            visible_text, {}, domain::FitMode::cover, presented.text_style);
        operator_page_.program_status()->set_live_details(std::move(details));
        if (audience_output_ == nullptr || !media_admitted) {
            return;
        }
        audience_output_->clear_slide_image();
        audience_output_->load_loop_video(path);
    }
}

}  // namespace shekinah::ui::main_window_internal
