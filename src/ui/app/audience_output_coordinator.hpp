#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/media/performance_profile.hpp"
#include "shekinah/media/transition.hpp"

#include <functional>
#include <memory>

class QScreen;

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::media {
class AudienceOutput;
}

namespace shekinah::ui::main_window_internal {
class LiveOutputCoordinator;
}

namespace shekinah::ui {

class AudienceOutputCoordinator final {
public:
    AudienceOutputCoordinator(main_window_internal::LiveOutputCoordinator& live_output,
                              application::PresentationService& presentation) noexcept;
    ~AudienceOutputCoordinator();

    AudienceOutputCoordinator(const AudienceOutputCoordinator&) = delete;
    AudienceOutputCoordinator& operator=(const AudienceOutputCoordinator&) = delete;

    void set_present_live_media_callback(std::function<void()> callback);
    void set_lyrics_transition(media::TransitionSpec spec);
    void set_performance_profile(media::PerformanceProfile profile);
    media::AudienceOutput* ensure();
    [[nodiscard]] media::AudienceOutput* current() const noexcept;
    void present(const domain::ProgramState& program) const;
    void show_fullscreen(QScreen* screen);
    void show_movable();
    void hide() const;

private:
    main_window_internal::LiveOutputCoordinator& live_output_;
    application::PresentationService& presentation_;
    std::function<void()> present_live_media_;
    media::TransitionSpec lyrics_transition_{};
    media::PerformanceProfile performance_profile_{};
    std::unique_ptr<media::AudienceOutput> output_;
};

}  // namespace shekinah::ui
