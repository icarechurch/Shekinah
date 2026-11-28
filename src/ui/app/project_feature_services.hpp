#pragma once

#include <memory>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class AssetFeatureServices;
class ContentFeatureServices;
class ContentPersistenceCoordinator;
class LibraryFeatureServices;
class ProjectOperationsServices;

// Owns project-scoped use cases and their storage boundary. The window keeps
// only the composition handle; feature files consume the narrow coordinator
// references exposed here.
class ProjectFeatureServices final {
public:
    explicit ProjectFeatureServices(application::PresentationService& presentation);
    ~ProjectFeatureServices();

    ProjectFeatureServices(const ProjectFeatureServices&) = delete;
    ProjectFeatureServices& operator=(const ProjectFeatureServices&) = delete;

    storage::ProjectSession& session() noexcept;
    AssetFeatureServices& assets() noexcept;
    ContentFeatureServices& content() noexcept;
    LibraryFeatureServices& library() noexcept;
    ProjectOperationsServices& operations() noexcept;

private:
    std::unique_ptr<storage::ProjectSession> session_;
    std::unique_ptr<ContentPersistenceCoordinator> content_persistence_;
    std::unique_ptr<AssetFeatureServices> assets_;
    std::unique_ptr<ContentFeatureServices> content_;
    std::unique_ptr<LibraryFeatureServices> library_;
    std::unique_ptr<ProjectOperationsServices> operations_;
};

}  // namespace shekinah::ui
