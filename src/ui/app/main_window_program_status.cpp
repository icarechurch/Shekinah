#include "shekinah/ui/main_window.hpp"

#include "shekinah/media/audience_output.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"
#include "program_status_coordinator.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::update_program_status() {
    auto projection = program_status_coordinator_->project();
    operator_page_->set_service_order_live_content(std::move(projection.live_content));
    operator_page_->cue_grid()->set_live_cue(std::move(projection.selected_live_cue));
    operator_page_->program_status()->set_program(projection.program);
    if (audience_output_) {
        audience_output_->present(projection.program);
    }
    present_live_media();
}

}  // namespace shekinah::ui
