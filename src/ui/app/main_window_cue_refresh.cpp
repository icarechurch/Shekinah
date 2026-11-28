#include "shekinah/ui/main_window.hpp"

#include "cue_refresh_coordinator.hpp"
#include "operator_feature_services.hpp"
#include "operator_page_projection_coordinator.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::refresh_cues() {
    const auto selected = presentation_.selected_item();
    const auto selected_content = selected.has_value()
                                      ? std::optional<domain::ContentRef>{selected->content}
                                      : std::nullopt;
    auto projection = operator_services_->cue_refresh().refresh(selected_content);
    operator_services_->page_projection().apply_cues(std::move(projection));
}

}  // namespace shekinah::ui
