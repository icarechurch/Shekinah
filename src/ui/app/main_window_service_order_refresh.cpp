#include "shekinah/ui/main_window.hpp"

#include "service_order_refresh_coordinator.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"
#include "shekinah/ui/service_order_widget.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::refresh_service_order() {
    auto projection = service_order_refresh_coordinator_->refresh();
    operator_page_->set_service_order(std::move(projection.views));
    if (projection.select_first) {
        operator_page_->service_order_widget()->select_row(0);
    } else {
        operator_page_->cue_grid()->set_cues({});
        operator_page_->set_active_presentation_title({});
    }
    update_program_status();
}

}  // namespace shekinah::ui
