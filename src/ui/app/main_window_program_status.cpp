#include "shekinah/ui/main_window.hpp"

#include "audience_output_coordinator.hpp"
#include "operator_feature_services.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "program_status_coordinator.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::update_program_status() {
    ++remote_revision_;
    auto projection = operator_services_->program_status().project();
    const auto program = projection.program;
    operator_services_->page_projection().apply_program_status(std::move(projection));
    audience_output_services_->present(program);
    present_live_media();
}

}  // namespace shekinah::ui
