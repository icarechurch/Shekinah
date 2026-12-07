#include "program_status_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"

namespace shekinah::ui {

ProgramStatusCoordinator::ProgramStatusCoordinator(
    application::PresentationService& presentation) noexcept
    : presentation_(presentation) {}

ProgramStatusProjection ProgramStatusCoordinator::project() const {
    ProgramStatusProjection projection;
    projection.program = presentation_.program();
    const auto selected_item = presentation_.selected_item();
    if (projection.program.mode == domain::ProgramMode::cue &&
        projection.program.live_cue.has_value() && selected_item.has_value() &&
        projection.program.live_cue->content == selected_item->content) {
        projection.selected_live_cue = projection.program.live_cue->cue;
    }
    if (projection.program.mode == domain::ProgramMode::cue &&
        projection.program.live_cue.has_value()) {
        projection.live_content = projection.program.live_cue->content;
    }
    return projection;
}

}  // namespace shekinah::ui
