#pragma once

#include <memory>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class AssetCatalogCoordinator;
class ContentIdAllocator;
class LibraryCatalogCoordinator;
class ProjectLifecycleCoordinator;
class ServiceOrderCoordinator;

class ProjectOperationsServices final {
public:
    ProjectOperationsServices(storage::ProjectSession& session,
                              application::PresentationService& presentation,
                              AssetCatalogCoordinator& assets,
                              ContentIdAllocator& content_ids);
    ~ProjectOperationsServices();

    ProjectOperationsServices(const ProjectOperationsServices&) = delete;
    ProjectOperationsServices& operator=(const ProjectOperationsServices&) = delete;

    LibraryCatalogCoordinator& library_catalog() noexcept;
    ProjectLifecycleCoordinator& lifecycle() noexcept;
    ServiceOrderCoordinator& service_order() noexcept;

private:
    std::unique_ptr<LibraryCatalogCoordinator> library_catalog_;
    std::unique_ptr<ServiceOrderCoordinator> service_order_;
    std::unique_ptr<ProjectLifecycleCoordinator> lifecycle_;
};

}  // namespace shekinah::ui
