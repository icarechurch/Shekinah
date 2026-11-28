#include "content_feature_services.hpp"

#include "asset_feature_services.hpp"
#include "content_id_allocator.hpp"
#include "content_persistence_coordinator.hpp"
#include "sermon_authoring_coordinator.hpp"
#include "sermon_import_coordinator.hpp"
#include "slide_inspection_coordinator.hpp"
#include "slide_mutation_coordinator.hpp"
#include "song_authoring_coordinator.hpp"
#include "song_import_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

ContentFeatureServices::ContentFeatureServices(
    storage::ProjectSession& session,
    AssetFeatureServices& assets,
    ContentPersistenceCoordinator& persistence)
    : persistence_(persistence) {
    ids_ = std::make_unique<ContentIdAllocator>(session);
    sermon_import_ = std::make_unique<SermonImportCoordinator>(session);
    sermon_authoring_ = std::make_unique<SermonAuthoringCoordinator>(
        session, assets.importer(), persistence_);
    song_authoring_ = std::make_unique<SongAuthoringCoordinator>(session, persistence_);
    song_import_ = std::make_unique<SongImportCoordinator>(session, persistence_);
    slide_inspection_ = std::make_unique<SlideInspectionCoordinator>(session, persistence_);
    slide_mutation_ = std::make_unique<SlideMutationCoordinator>(session, persistence_);
}

ContentFeatureServices::~ContentFeatureServices() = default;

ContentIdAllocator& ContentFeatureServices::ids() noexcept { return *ids_; }

domain::Result<domain::Song> ContentFeatureServices::save_song(const domain::Song& song) {
    return persistence_.save_song(song);
}

SermonAuthoringCoordinator& ContentFeatureServices::sermon_authoring() noexcept {
    return *sermon_authoring_;
}

SermonImportCoordinator& ContentFeatureServices::sermon_import() noexcept {
    return *sermon_import_;
}

SlideInspectionCoordinator& ContentFeatureServices::slide_inspection() noexcept {
    return *slide_inspection_;
}

SlideMutationCoordinator& ContentFeatureServices::slide_mutation() noexcept {
    return *slide_mutation_;
}

SongAuthoringCoordinator& ContentFeatureServices::song_authoring() noexcept {
    return *song_authoring_;
}

SongImportCoordinator& ContentFeatureServices::song_import() noexcept { return *song_import_; }

}  // namespace shekinah::ui
