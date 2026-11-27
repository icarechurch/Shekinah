#pragma once

#include "shekinah/ui/service_order_view.hpp"

#include <vector>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class ServiceOrderCoordinator;
class ServiceOrderViewCoordinator;

struct ServiceOrderRefreshProjection {
    std::vector<ServiceOrderView> views;
    bool select_first{false};
};

class ServiceOrderRefreshCoordinator final {
public:
    ServiceOrderRefreshCoordinator(storage::ProjectSession& session,
                                   application::PresentationService& presentation,
                                   ServiceOrderCoordinator& service_orders,
                                   ServiceOrderViewCoordinator& view_coordinator) noexcept;

    [[nodiscard]] ServiceOrderRefreshProjection refresh();

private:
    storage::ProjectSession& session_;
    application::PresentationService& presentation_;
    ServiceOrderCoordinator& service_orders_;
    ServiceOrderViewCoordinator& view_coordinator_;
};

}  // namespace shekinah::ui
