#include "service_order_refresh_coordinator.hpp"

#include "service_order_coordinator.hpp"
#include "service_order_view_coordinator.hpp"
#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"
#include "shekinah/storage/sermon_repository.hpp"
#include "shekinah/storage/song_repository.hpp"

namespace shekinah::ui {

ServiceOrderRefreshCoordinator::ServiceOrderRefreshCoordinator(
    storage::ProjectSession& session,
    application::PresentationService& presentation,
    ServiceOrderCoordinator& service_orders,
    ServiceOrderViewCoordinator& view_coordinator) noexcept
    : session_(session),
      presentation_(presentation),
      service_orders_(service_orders),
      view_coordinator_(view_coordinator) {}

ServiceOrderRefreshProjection ServiceOrderRefreshCoordinator::refresh() {
    presentation_.reset();
    ServiceOrderRefreshProjection projection;
    if (session_.songs() == nullptr || session_.sermons() == nullptr) {
        return projection;
    }

    const auto loaded = service_orders_.load_default_order();
    if (!loaded) {
        return projection;
    }

    projection.views = view_coordinator_.make_views(*loaded, presentation_.program());
    presentation_.set_service_order(*loaded);
    projection.select_first = !loaded->empty();
    return projection;
}

}  // namespace shekinah::ui
