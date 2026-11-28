#include "service_order_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

#include <utility>

namespace shekinah::ui {
namespace {

const domain::ServiceOrderId kDefaultOrderId{"default-service"};

}  // namespace

ServiceOrderCoordinator::ServiceOrderCoordinator(storage::ProjectSession& session) noexcept
    : session_(session) {}

domain::Status ServiceOrderCoordinator::ensure_default_order() {
    return session_.ensure_service_order(kDefaultOrderId, "Service Order");
}

domain::Result<domain::ServiceOrderItem> ServiceOrderCoordinator::append(
    domain::ContentRef content) {
    return session_.append_to_service_order(kDefaultOrderId, std::move(content));
}

domain::Status ServiceOrderCoordinator::remove(const domain::ServiceOrderItemId& item_id) {
    return session_.remove_service_order_item(item_id);
}

domain::Status ServiceOrderCoordinator::move(
    const domain::ServiceOrderItemId& item_id, std::int64_t target_ordinal) {
    return session_.move_service_order_item(item_id, target_ordinal);
}

domain::Result<std::vector<domain::ServiceOrderItem>>
ServiceOrderCoordinator::load_default_order() const {
    return session_.load_service_order(kDefaultOrderId);
}

}  // namespace shekinah::ui
