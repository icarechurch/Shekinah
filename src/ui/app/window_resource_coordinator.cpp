#include "window_resource_coordinator.hpp"

#include "shekinah/application/resource_governor.hpp"
#include "window_resource_pools.hpp"

#include <utility>

namespace shekinah::ui {

class WindowResourceCoordinator::Impl final {
public:
    WindowResourcePools pools;
    application::ResourceGovernor governor{pools};
};

WindowResourceCoordinator::WindowResourceCoordinator() : impl_(std::make_unique<Impl>()) {}

WindowResourceCoordinator::~WindowResourceCoordinator() = default;

void WindowResourceCoordinator::set_purge_callback(std::function<void()> purge_callback) {
    impl_->pools.set_purge_callback(std::move(purge_callback));
}

void WindowResourceCoordinator::sample(std::size_t working_set_bytes) {
    impl_->governor.on_working_set_sample(working_set_bytes);
}

std::size_t WindowResourceCoordinator::last_working_set_bytes() const noexcept {
    return impl_->governor.last_sample_bytes();
}

bool WindowResourceCoordinator::live_media_admitted() const noexcept {
    return impl_->governor.may_load_live_media();
}

}  // namespace shekinah::ui
