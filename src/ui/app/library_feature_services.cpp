#include "library_feature_services.hpp"

#include "asset_catalog_coordinator.hpp"
#include "library_catalog_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"
#include "shekinah/ui/library_dock_widget.hpp"

namespace shekinah::ui {

LibraryFeatureServices::LibraryFeatureServices(storage::ProjectSession& session,
                                               AssetCatalogCoordinator& assets)
    : catalog_(std::make_unique<LibraryCatalogCoordinator>(session, assets)) {}

LibraryFeatureServices::~LibraryFeatureServices() = default;

void LibraryFeatureServices::refresh(LibraryDockWidget& library) {
    catalog_->refresh(library);
}

}  // namespace shekinah::ui
