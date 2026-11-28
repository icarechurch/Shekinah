#include "project_feature_services.hpp"

#include "asset_catalog_coordinator.hpp"
#include "asset_import_coordinator.hpp"
#include "asset_slide_insertion_coordinator.hpp"
#include "content_id_allocator.hpp"
#include "content_persistence_coordinator.hpp"
#include "library_catalog_coordinator.hpp"
#include "project_lifecycle_coordinator.hpp"
#include "sermon_authoring_coordinator.hpp"
#include "sermon_import_coordinator.hpp"
#include "slide_inspection_coordinator.hpp"
#include "slide_mutation_coordinator.hpp"
#include "song_asset_coordinator.hpp"
#include "song_authoring_coordinator.hpp"
#include "song_import_coordinator.hpp"
#include "service_order_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

ProjectFeatureServices::ProjectFeatureServices(
    application::PresentationService& presentation)
    : session_(std::make_unique<storage::ProjectSession>()) {
    content_ids_ = std::make_unique<ContentIdAllocator>(*session_);
    asset_catalog_ = std::make_unique<AssetCatalogCoordinator>(*session_);
    asset_import_ = std::make_unique<AssetImportCoordinator>(*session_);
    sermon_import_ = std::make_unique<SermonImportCoordinator>(*session_);
    content_persistence_ =
        std::make_unique<ContentPersistenceCoordinator>(*session_, presentation);
    sermon_authoring_ = std::make_unique<SermonAuthoringCoordinator>(
        *session_, *asset_import_, *content_persistence_);
    song_authoring_ =
        std::make_unique<SongAuthoringCoordinator>(*session_, *content_persistence_);
    song_import_ =
        std::make_unique<SongImportCoordinator>(*session_, *content_persistence_);
    asset_slide_insertion_ = std::make_unique<AssetSlideInsertionCoordinator>(
        *session_, *content_persistence_);
    song_asset_ =
        std::make_unique<SongAssetCoordinator>(*session_, *content_persistence_);
    slide_mutation_ =
        std::make_unique<SlideMutationCoordinator>(*session_, *content_persistence_);
    slide_inspection_ =
        std::make_unique<SlideInspectionCoordinator>(*session_, *content_persistence_);
    library_catalog_ =
        std::make_unique<LibraryCatalogCoordinator>(*session_, *asset_catalog_);
    service_order_ = std::make_unique<ServiceOrderCoordinator>(*session_);
    lifecycle_ = std::make_unique<ProjectLifecycleCoordinator>(
        *session_, presentation, *service_order_, *content_ids_);
}

ProjectFeatureServices::~ProjectFeatureServices() = default;

storage::ProjectSession& ProjectFeatureServices::session() noexcept { return *session_; }

AssetCatalogCoordinator& ProjectFeatureServices::asset_catalog() noexcept {
    return *asset_catalog_;
}

AssetImportCoordinator& ProjectFeatureServices::asset_import() noexcept {
    return *asset_import_;
}

AssetSlideInsertionCoordinator& ProjectFeatureServices::asset_slide_insertion() noexcept {
    return *asset_slide_insertion_;
}

ContentIdAllocator& ProjectFeatureServices::content_ids() noexcept { return *content_ids_; }

ContentPersistenceCoordinator& ProjectFeatureServices::content_persistence() noexcept {
    return *content_persistence_;
}

LibraryCatalogCoordinator& ProjectFeatureServices::library_catalog() noexcept {
    return *library_catalog_;
}

ProjectLifecycleCoordinator& ProjectFeatureServices::lifecycle() noexcept { return *lifecycle_; }

SermonAuthoringCoordinator& ProjectFeatureServices::sermon_authoring() noexcept {
    return *sermon_authoring_;
}

SermonImportCoordinator& ProjectFeatureServices::sermon_import() noexcept {
    return *sermon_import_;
}

SlideInspectionCoordinator& ProjectFeatureServices::slide_inspection() noexcept {
    return *slide_inspection_;
}

SlideMutationCoordinator& ProjectFeatureServices::slide_mutation() noexcept {
    return *slide_mutation_;
}

ServiceOrderCoordinator& ProjectFeatureServices::service_order() noexcept {
    return *service_order_;
}

SongAssetCoordinator& ProjectFeatureServices::song_asset() noexcept { return *song_asset_; }

SongAuthoringCoordinator& ProjectFeatureServices::song_authoring() noexcept {
    return *song_authoring_;
}

SongImportCoordinator& ProjectFeatureServices::song_import() noexcept { return *song_import_; }

}  // namespace shekinah::ui
