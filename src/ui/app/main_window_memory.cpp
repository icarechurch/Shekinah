#include "shekinah/ui/main_window.hpp"

#include "window_resource_services.hpp"

namespace shekinah::ui {

void ShekinahWindow::sample_memory_usage(std::size_t working_set_bytes) {
    resource_services_->sample(working_set_bytes);
}

std::size_t ShekinahWindow::last_working_set_bytes() const noexcept {
    return resource_services_->last_working_set_bytes();
}

bool ShekinahWindow::live_media_admitted() const noexcept {
    return resource_services_->live_media_admitted();
}

}  // namespace shekinah::ui
