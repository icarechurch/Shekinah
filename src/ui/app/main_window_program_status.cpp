#include "shekinah/ui/main_window.hpp"

#include "shekinah/media/audience_output.hpp"
#include "operator_feature_services.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "program_status_coordinator.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::update_program_status() {
    auto projection = operator_services_->program_status().project();
    const auto program = projection.program;
    operator_services_->page_projection().apply_program_status(std::move(projection));
    if (audience_output_) {
        audience_output_->present(program);
    }
    present_live_media();
}

}  // namespace shekinah::ui
