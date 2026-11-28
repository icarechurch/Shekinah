#pragma once

#include <memory>

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class AssetCatalogCoordinator;
class AssetImportCoordinator;
class AssetSlideInsertionCoordinator;
class ContentPersistenceCoordinator;
class SongAssetCoordinator;

class AssetFeatureServices final {
public:
    AssetFeatureServices(storage::ProjectSession& session,
                         ContentPersistenceCoordinator& content_persistence);
    ~AssetFeatureServices();

    AssetFeatureServices(const AssetFeatureServices&) = delete;
    AssetFeatureServices& operator=(const AssetFeatureServices&) = delete;

    AssetCatalogCoordinator& catalog() noexcept;
    AssetImportCoordinator& importer() noexcept;
    AssetSlideInsertionCoordinator& slide_insertion() noexcept;
    SongAssetCoordinator& song_assets() noexcept;

private:
    std::unique_ptr<AssetCatalogCoordinator> catalog_;
    std::unique_ptr<AssetImportCoordinator> importer_;
    std::unique_ptr<AssetSlideInsertionCoordinator> slide_insertion_;
    std::unique_ptr<SongAssetCoordinator> song_assets_;
};

}  // namespace shekinah::ui
