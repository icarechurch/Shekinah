#include "project_feature_services.hpp"

#include "asset_feature_services.hpp"
#include "content_id_allocator.hpp"
#include "content_persistence_coordinator.hpp"
#include "library_catalog_coordinator.hpp"
#include "project_lifecycle_coordinator.hpp"
#include "sermon_authoring_coordinator.hpp"
#include "sermon_import_coordinator.hpp"
#include "slide_inspection_coordinator.hpp"
#include "slide_mutation_coordinator.hpp"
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
    sermon_import_ = std::make_unique<SermonImportCoordinator>(*session_);
    content_persistence_ =
        std::make_unique<ContentPersistenceCoordinator>(*session_, presentation);
    assets_ = std::make_unique<AssetFeatureServices>(*session_, *content_persistence_);
    sermon_authoring_ = std::make_unique<SermonAuthoringCoordinator>(
        *session_, assets_->importer(), *content_persistence_);
    song_authoring_ =
        std::make_unique<SongAuthoringCoordinator>(*session_, *content_persistence_);
    song_import_ =
        std::make_unique<SongImportCoordinator>(*session_, *content_persistence_);
    slide_mutation_ =
        std::make_unique<SlideMutationCoordinator>(*session_, *content_persistence_);
    slide_inspection_ =
        std::make_unique<SlideInspectionCoordinator>(*session_, *content_persistence_);
    library_catalog_ =
        std::make_unique<LibraryCatalogCoordinator>(*session_, assets_->catalog());
    service_order_ = std::make_unique<ServiceOrderCoordinator>(*session_);
    lifecycle_ = std::make_unique<ProjectLifecycleCoordinator>(
        *session_, presentation, *service_order_, *content_ids_);
}

ProjectFeatureServices::~ProjectFeatureServices() = default;

storage::ProjectSession& ProjectFeatureServices::session() noexcept { return *session_; }

AssetFeatureServices& ProjectFeatureServices::assets() noexcept { return *assets_; }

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

SongAuthoringCoordinator& ProjectFeatureServices::song_authoring() noexcept {
    return *song_authoring_;
}

SongImportCoordinator& ProjectFeatureServices::song_import() noexcept { return *song_import_; }

}  // namespace shekinah::ui
