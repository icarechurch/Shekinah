#include "shekinah/media/transition.hpp"

#include <algorithm>

namespace shekinah::media {

void TransitionController::start(TransitionSpec spec, TimePoint now) {
    spec_ = spec;
    started_at_ = now;
    ++generation_;
    active_ = spec_.type != TransitionType::instant_cut && spec_.duration.count() > 0;
}

void TransitionController::cancel() noexcept { active_ = false; }

void TransitionController::complete() noexcept { active_ = false; }

TransitionSample TransitionController::sample(TimePoint now) const noexcept {
    if (!active_) {
        return TransitionSample{spec_.type, 1.0, generation_, false};
    }

    const auto elapsed = std::chrono::duration<double, std::milli>{now - started_at_}.count();
    const double duration = static_cast<double>(spec_.duration.count());
    const double progress = std::clamp(elapsed / duration, 0.0, 1.0);
    return TransitionSample{spec_.type, progress, generation_, progress < 1.0};
}

}  // namespace shekinah::media
