#include "operator_page_projection_coordinator.hpp"

#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"
#include "shekinah/ui/service_order_widget.hpp"

#include <utility>

namespace shekinah::ui {

OperatorPageProjectionCoordinator::OperatorPageProjectionCoordinator(
    OperatorPage& page) noexcept
    : page_(page) {}

void OperatorPageProjectionCoordinator::apply_cues(CueRefreshProjection projection) const {
    page_.cue_grid()->set_cues(std::move(projection.views.cues));
    page_.program_status()->set_item_cues(
        std::move(projection.views.title), std::move(projection.views.quick_cues));
    if (projection.active_presentation_title.has_value()) {
        page_.set_active_presentation_title(*projection.active_presentation_title);
    }
}

void OperatorPageProjectionCoordinator::apply_playlist(
    PlaylistRefreshProjection projection) const {
    page_.set_playlists(std::move(projection.playlists));
    page_.set_active_playlist(std::move(projection.active_playlist));
    page_.set_service_order(std::move(projection.views));
    if (projection.select_first) {
        page_.service_order_widget()->select_row(0);
    } else {
        page_.cue_grid()->set_cues({});
        page_.set_active_presentation_title({});
    }
}

void OperatorPageProjectionCoordinator::apply_service_order(
    ServiceOrderRefreshProjection projection) const {
    page_.set_service_order(std::move(projection.views));
    if (projection.select_first) {
        page_.service_order_widget()->select_row(0);
    } else {
        page_.cue_grid()->set_cues({});
        page_.set_active_presentation_title({});
    }
}

void OperatorPageProjectionCoordinator::apply_program_status(
    ProgramStatusProjection projection) const {
    page_.set_service_order_live_content(std::move(projection.live_content));
    page_.cue_grid()->set_live_cue(std::move(projection.selected_live_cue));
    page_.program_status()->set_program(projection.program);
}

}  // namespace shekinah::ui
