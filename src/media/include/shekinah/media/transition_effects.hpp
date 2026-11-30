#pragma once

#include "shekinah/media/transition.hpp"

namespace shekinah::media {

struct TransitionLayer {
    double opacity{1.0};
    double translation_x{0.0};
    double translation_y{0.0};
    double scale{1.0};
};

struct TransitionFrame {
    TransitionLayer outgoing{0.0, 0.0, 0.0, 1.0};
    TransitionLayer incoming{1.0, 0.0, 0.0, 1.0};
};

[[nodiscard]] TransitionFrame transition_frame(
    TransitionType type, double progress, double viewport_width, double viewport_height) noexcept;

}  // namespace shekinah::media
