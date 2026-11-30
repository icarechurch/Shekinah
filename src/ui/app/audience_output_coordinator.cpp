#include "audience_output_coordinator.hpp"

#include "live_output_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/media/audience_output.hpp"
#include "shekinah/ui/support/app_icon.hpp"

#include <utility>

namespace shekinah::ui {

AudienceOutputCoordinator::AudienceOutputCoordinator(
    main_window_internal::LiveOutputCoordinator& live_output,
    application::PresentationService& presentation) noexcept
    : live_output_(live_output), presentation_(presentation) {}

AudienceOutputCoordinator::~AudienceOutputCoordinator() = default;

void AudienceOutputCoordinator::set_present_live_media_callback(std::function<void()> callback) {
    present_live_media_ = std::move(callback);
}

void AudienceOutputCoordinator::set_lyrics_transition(media::TransitionSpec spec) {
    lyrics_transition_ = spec;
    if (output_) {
        output_->set_lyrics_transition(lyrics_transition_);
    }
}

void AudienceOutputCoordinator::set_performance_profile(media::PerformanceProfile profile) {
    performance_profile_ = profile;
    if (output_) {
        output_->set_performance_profile(performance_profile_);
    }
}

media::AudienceOutput* AudienceOutputCoordinator::ensure() {
    if (output_) {
        return output_.get();
    }

    output_ = std::make_unique<media::AudienceOutput>();
    output_->set_lyrics_transition(lyrics_transition_);
    output_->set_performance_profile(performance_profile_);
    live_output_.set_audience_output(output_.get());
    output_->setWindowIcon(app_icon());
    output_->present(presentation_.program());
    if (present_live_media_) {
        present_live_media_();
    }
    return output_.get();
}

media::AudienceOutput* AudienceOutputCoordinator::current() const noexcept {
    return output_.get();
}

void AudienceOutputCoordinator::present(const domain::ProgramState& program) const {
    if (output_) {
        output_->present(program);
    }
}

void AudienceOutputCoordinator::show_fullscreen(QScreen* screen) {
    ensure()->show_fullscreen(screen);
}

void AudienceOutputCoordinator::show_movable() { ensure()->show_movable(); }

void AudienceOutputCoordinator::hide() const {
    if (output_) {
        output_->hide();
    }
}

}  // namespace shekinah::ui
