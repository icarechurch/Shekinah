#include "shekinah/media/transition_effects.hpp"

#include <algorithm>

namespace shekinah::media {
namespace {

double smoothstep(double progress) noexcept {
    const double clamped = std::clamp(progress, 0.0, 1.0);
    return clamped * clamped * (3.0 - 2.0 * clamped);
}

}  // namespace

TransitionFrame transition_frame(
    TransitionType type, double progress, double viewport_width, double viewport_height) noexcept {
    const double eased = smoothstep(progress);
    switch (type) {
    case TransitionType::instant_cut:
        return {};
    case TransitionType::fade: {
        const double outgoing_opacity = std::max(0.0, 1.0 - 2.0 * eased);
        const double incoming_opacity = std::max(0.0, 2.0 * eased - 1.0);
        return TransitionFrame{
            TransitionLayer{outgoing_opacity, 0.0, 0.0, 1.0},
            TransitionLayer{incoming_opacity, 0.0, 0.0, 1.0},
        };
    }
    case TransitionType::crossfade:
        return TransitionFrame{
            TransitionLayer{1.0 - eased, 0.0, 0.0, 1.0},
            TransitionLayer{eased, 0.0, 0.0, 1.0},
        };
    case TransitionType::slide_left:
        return TransitionFrame{
            TransitionLayer{1.0, -viewport_width * eased, 0.0, 1.0},
            TransitionLayer{1.0, viewport_width * (1.0 - eased), 0.0, 1.0},
        };
    case TransitionType::slide_right:
        return TransitionFrame{
            TransitionLayer{1.0, viewport_width * eased, 0.0, 1.0},
            TransitionLayer{1.0, -viewport_width * (1.0 - eased), 0.0, 1.0},
        };
    case TransitionType::slide_up:
        return TransitionFrame{
            TransitionLayer{1.0, 0.0, -viewport_height * eased, 1.0},
            TransitionLayer{1.0, 0.0, viewport_height * (1.0 - eased), 1.0},
        };
    case TransitionType::slide_down:
        return TransitionFrame{
            TransitionLayer{1.0, 0.0, viewport_height * eased, 1.0},
            TransitionLayer{1.0, 0.0, -viewport_height * (1.0 - eased), 1.0},
        };
    case TransitionType::scale_in:
        return TransitionFrame{
            TransitionLayer{1.0, 0.0, 0.0, 1.0},
            TransitionLayer{eased, 0.0, 0.0, 0.8 + 0.2 * eased},
        };
    case TransitionType::scale_out:
        return TransitionFrame{
            TransitionLayer{1.0 - eased, 0.0, 0.0, 1.0 + 0.2 * eased},
            TransitionLayer{eased, 0.0, 0.0, 1.0},
        };
    }
    return {};
}

}  // namespace shekinah::media
