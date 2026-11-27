#include "cue_refresh_coordinator.hpp"

#include "cue_presentation_coordinator.hpp"

namespace shekinah::ui {

CueRefreshCoordinator::CueRefreshCoordinator(
    CuePresentationCoordinator& cue_presentation) noexcept
    : cue_presentation_(cue_presentation) {}

CueRefreshProjection CueRefreshCoordinator::refresh(
    const std::optional<domain::ContentRef>& selected_content) const {
    CueRefreshProjection projection;
    if (!selected_content.has_value() || !cue_presentation_.ready()) {
        projection.active_presentation_title = QString{};
        return projection;
    }

    const auto presented = cue_presentation_.load(*selected_content);
    if (!presented) {
        return projection;
    }

    projection.views = main_window_internal::make_cue_views(*presented);
    projection.active_presentation_title = projection.views.title;
    return projection;
}

}  // namespace shekinah::ui
