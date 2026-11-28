#pragma once

#include <memory>

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class AssetCatalogCoordinator;
class LibraryCatalogCoordinator;
class LibraryDockWidget;

class LibraryFeatureServices final {
public:
    LibraryFeatureServices(storage::ProjectSession& session,
                           AssetCatalogCoordinator& assets);
    ~LibraryFeatureServices();

    LibraryFeatureServices(const LibraryFeatureServices&) = delete;
    LibraryFeatureServices& operator=(const LibraryFeatureServices&) = delete;

    void refresh(LibraryDockWidget& library);

private:
    std::unique_ptr<LibraryCatalogCoordinator> catalog_;
};

}  // namespace shekinah::ui
