#include "window_resource_services.hpp"

#include "window_resource_coordinator.hpp"

#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"

#include <utility>

namespace shekinah::ui {

WindowResourceServices::WindowResourceServices(OperatorPage& operator_page)
    : operator_page_(operator_page),
      coordinator_(std::make_unique<WindowResourceCoordinator>()) {}

WindowResourceServices::~WindowResourceServices() = default;

void WindowResourceServices::set_purge_callback(std::function<void()> purge_callback) {
    coordinator_->set_purge_callback(std::move(purge_callback));
}

void WindowResourceServices::sample(std::size_t working_set_bytes) {
    coordinator_->sample(working_set_bytes);
    if (operator_page_.program_status() != nullptr) {
        operator_page_.program_status()->set_memory_status(
            last_working_set_bytes(), live_media_admitted());
    }
}

std::size_t WindowResourceServices::last_working_set_bytes() const noexcept {
    return coordinator_->last_working_set_bytes();
}

bool WindowResourceServices::live_media_admitted() const noexcept {
    return coordinator_->live_media_admitted();
}

}  // namespace shekinah::ui
