#include "project_operations_services.hpp"

#include "asset_catalog_coordinator.hpp"
#include "content_id_allocator.hpp"
#include "library_catalog_coordinator.hpp"
#include "project_lifecycle_coordinator.hpp"
#include "service_order_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

ProjectOperationsServices::ProjectOperationsServices(
    storage::ProjectSession& session,
    application::PresentationService& presentation,
    AssetCatalogCoordinator& assets,
    ContentIdAllocator& content_ids) {
    library_catalog_ = std::make_unique<LibraryCatalogCoordinator>(session, assets);
    service_order_ = std::make_unique<ServiceOrderCoordinator>(session);
    lifecycle_ = std::make_unique<ProjectLifecycleCoordinator>(
        session, presentation, *service_order_, content_ids);
}

ProjectOperationsServices::~ProjectOperationsServices() = default;

LibraryCatalogCoordinator& ProjectOperationsServices::library_catalog() noexcept {
    return *library_catalog_;
}

ProjectLifecycleCoordinator& ProjectOperationsServices::lifecycle() noexcept {
    return *lifecycle_;
}

ServiceOrderCoordinator& ProjectOperationsServices::service_order() noexcept {
    return *service_order_;
}

}  // namespace shekinah::ui
