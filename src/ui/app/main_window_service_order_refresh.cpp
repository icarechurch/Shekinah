#include "shekinah/ui/main_window.hpp"

#include "operator_page_projection_coordinator.hpp"
#include "service_order_refresh_coordinator.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::refresh_service_order() {
    auto projection = service_order_refresh_coordinator_->refresh();
    operator_page_projection_coordinator_->apply_service_order(std::move(projection));
    update_program_status();
}

}  // namespace shekinah::ui
