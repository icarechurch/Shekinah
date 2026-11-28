#include "shekinah/ui/main_window.hpp"

#include "operator_feature_services.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "service_order_refresh_coordinator.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::refresh_service_order() {
    auto projection = operator_services_->service_order_refresh().refresh();
    operator_services_->page_projection().apply_service_order(std::move(projection));
    update_program_status();
}

}  // namespace shekinah::ui
