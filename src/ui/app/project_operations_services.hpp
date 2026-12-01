#pragma once

#include <memory>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class ContentIdAllocator;
class ProjectLifecycleCoordinator;
class PlaylistCoordinator;
class ServiceOrderCoordinator;

class ProjectOperationsServices final {
public:
    ProjectOperationsServices(storage::ProjectSession& session,
                              application::PresentationService& presentation,
                              ContentIdAllocator& content_ids);
    ~ProjectOperationsServices();

    ProjectOperationsServices(const ProjectOperationsServices&) = delete;
    ProjectOperationsServices& operator=(const ProjectOperationsServices&) = delete;

    ProjectLifecycleCoordinator& lifecycle() noexcept;
    PlaylistCoordinator& playlists() noexcept;
    ServiceOrderCoordinator& service_order() noexcept;

private:
    std::unique_ptr<PlaylistCoordinator> playlists_;
    std::unique_ptr<ServiceOrderCoordinator> service_order_;
    std::unique_ptr<ProjectLifecycleCoordinator> lifecycle_;
};

}  // namespace shekinah::ui
