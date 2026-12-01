#include "project_operations_services.hpp"

#include "content_id_allocator.hpp"
#include "playlist_coordinator.hpp"
#include "project_lifecycle_coordinator.hpp"
#include "service_order_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

ProjectOperationsServices::ProjectOperationsServices(
    storage::ProjectSession& session,
    application::PresentationService& presentation,
    ContentIdAllocator& content_ids) {
    playlists_ = std::make_unique<PlaylistCoordinator>(session);
    service_order_ = std::make_unique<ServiceOrderCoordinator>(session);
    lifecycle_ = std::make_unique<ProjectLifecycleCoordinator>(
        session, presentation, *service_order_, content_ids);
}

ProjectOperationsServices::~ProjectOperationsServices() = default;

ProjectLifecycleCoordinator& ProjectOperationsServices::lifecycle() noexcept {
    return *lifecycle_;
}

PlaylistCoordinator& ProjectOperationsServices::playlists() noexcept {
    return *playlists_;
}

ServiceOrderCoordinator& ProjectOperationsServices::service_order() noexcept {
    return *service_order_;
}

}  // namespace shekinah::ui
