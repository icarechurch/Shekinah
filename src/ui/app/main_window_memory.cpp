#include "shekinah/ui/main_window.hpp"

#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"
#include "window_resource_coordinator.hpp"

namespace shekinah::ui {

void ShekinahWindow::sample_memory_usage(std::size_t working_set_bytes) {
    if (resource_coordinator_) {
        resource_coordinator_->sample(working_set_bytes);
    }
    if (operator_page_ != nullptr && operator_page_->program_status() != nullptr) {
        operator_page_->program_status()->set_memory_status(
            last_working_set_bytes(), live_media_admitted());
    }
}

std::size_t ShekinahWindow::last_working_set_bytes() const noexcept {
    return resource_coordinator_ == nullptr ? 0 : resource_coordinator_->last_working_set_bytes();
}

bool ShekinahWindow::live_media_admitted() const noexcept {
    return resource_coordinator_ == nullptr || resource_coordinator_->live_media_admitted();
}

}  // namespace shekinah::ui
