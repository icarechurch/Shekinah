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
class AssetImportCoordinator;
class AssetSlideInsertionCoordinator;
class ContentIdAllocator;
class ContentPersistenceCoordinator;
class LibraryCatalogCoordinator;
class ProjectLifecycleCoordinator;
class SermonAuthoringCoordinator;
class SermonImportCoordinator;
class SlideInspectionCoordinator;
class SlideMutationCoordinator;
class ServiceOrderCoordinator;
class SongAssetCoordinator;
class SongAuthoringCoordinator;
class SongImportCoordinator;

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
    AssetCatalogCoordinator& asset_catalog() noexcept;
    AssetImportCoordinator& asset_import() noexcept;
    AssetSlideInsertionCoordinator& asset_slide_insertion() noexcept;
    ContentIdAllocator& content_ids() noexcept;
    ContentPersistenceCoordinator& content_persistence() noexcept;
    LibraryCatalogCoordinator& library_catalog() noexcept;
    ProjectLifecycleCoordinator& lifecycle() noexcept;
    SermonAuthoringCoordinator& sermon_authoring() noexcept;
    SermonImportCoordinator& sermon_import() noexcept;
    SlideInspectionCoordinator& slide_inspection() noexcept;
    SlideMutationCoordinator& slide_mutation() noexcept;
    ServiceOrderCoordinator& service_order() noexcept;
    SongAssetCoordinator& song_asset() noexcept;
    SongAuthoringCoordinator& song_authoring() noexcept;
    SongImportCoordinator& song_import() noexcept;

private:
    std::unique_ptr<storage::ProjectSession> session_;
    std::unique_ptr<AssetCatalogCoordinator> asset_catalog_;
    std::unique_ptr<AssetImportCoordinator> asset_import_;
    std::unique_ptr<AssetSlideInsertionCoordinator> asset_slide_insertion_;
    std::unique_ptr<ContentIdAllocator> content_ids_;
    std::unique_ptr<ContentPersistenceCoordinator> content_persistence_;
    std::unique_ptr<LibraryCatalogCoordinator> library_catalog_;
    std::unique_ptr<ProjectLifecycleCoordinator> lifecycle_;
    std::unique_ptr<SermonAuthoringCoordinator> sermon_authoring_;
    std::unique_ptr<SermonImportCoordinator> sermon_import_;
    std::unique_ptr<SlideInspectionCoordinator> slide_inspection_;
    std::unique_ptr<SlideMutationCoordinator> slide_mutation_;
    std::unique_ptr<ServiceOrderCoordinator> service_order_;
    std::unique_ptr<SongAssetCoordinator> song_asset_;
    std::unique_ptr<SongAuthoringCoordinator> song_authoring_;
    std::unique_ptr<SongImportCoordinator> song_import_;
};

}  // namespace shekinah::ui
