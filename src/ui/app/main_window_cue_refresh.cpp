#include "shekinah/ui/main_window.hpp"

#include "cue_refresh_coordinator.hpp"
#include "main_window_cue_views.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::refresh_cues() {
    const auto selected = presentation_.selected_item();
    const auto selected_content = selected.has_value()
                                      ? std::optional<domain::ContentRef>{selected->content}
                                      : std::nullopt;
    auto projection = cue_refresh_coordinator_->refresh(selected_content);
    operator_page_->cue_grid()->set_cues(std::move(projection.views.cues));
    operator_page_->program_status()->set_item_cues(
        std::move(projection.views.title), std::move(projection.views.quick_cues));
    if (projection.active_presentation_title.has_value()) {
        operator_page_->set_active_presentation_title(
            *projection.active_presentation_title);
    }
}

}  // namespace shekinah::ui
