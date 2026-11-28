#include "asset_feature_services.hpp"

#include "asset_catalog_coordinator.hpp"
#include "asset_import_coordinator.hpp"
#include "asset_slide_insertion_coordinator.hpp"
#include "song_asset_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

AssetFeatureServices::AssetFeatureServices(
    storage::ProjectSession& session,
    ContentPersistenceCoordinator& content_persistence) {
    catalog_ = std::make_unique<AssetCatalogCoordinator>(session);
    importer_ = std::make_unique<AssetImportCoordinator>(session);
    slide_insertion_ =
        std::make_unique<AssetSlideInsertionCoordinator>(session, content_persistence);
    song_assets_ = std::make_unique<SongAssetCoordinator>(session, content_persistence);
}

AssetFeatureServices::~AssetFeatureServices() = default;

AssetCatalogCoordinator& AssetFeatureServices::catalog() noexcept { return *catalog_; }

AssetImportCoordinator& AssetFeatureServices::importer() noexcept { return *importer_; }

AssetSlideInsertionCoordinator& AssetFeatureServices::slide_insertion() noexcept {
    return *slide_insertion_;
}

SongAssetCoordinator& AssetFeatureServices::song_assets() noexcept { return *song_assets_; }

}  // namespace shekinah::ui
