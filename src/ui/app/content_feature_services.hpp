#pragma once

#include <memory>

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class AssetFeatureServices;
class ContentIdAllocator;
class ContentPersistenceCoordinator;
class SermonAuthoringCoordinator;
class SermonImportCoordinator;
class SlideInspectionCoordinator;
class SlideMutationCoordinator;
class SongAuthoringCoordinator;
class SongImportCoordinator;

class ContentFeatureServices final {
public:
    ContentFeatureServices(storage::ProjectSession& session,
                           AssetFeatureServices& assets,
                           ContentPersistenceCoordinator& persistence);
    ~ContentFeatureServices();

    ContentFeatureServices(const ContentFeatureServices&) = delete;
    ContentFeatureServices& operator=(const ContentFeatureServices&) = delete;

    ContentIdAllocator& ids() noexcept;
    domain::Result<domain::Song> save_song(const domain::Song& song);
    SermonAuthoringCoordinator& sermon_authoring() noexcept;
    SermonImportCoordinator& sermon_import() noexcept;
    SlideInspectionCoordinator& slide_inspection() noexcept;
    SlideMutationCoordinator& slide_mutation() noexcept;
    SongAuthoringCoordinator& song_authoring() noexcept;
    SongImportCoordinator& song_import() noexcept;

private:
    std::unique_ptr<ContentIdAllocator> ids_;
    ContentPersistenceCoordinator& persistence_;
    std::unique_ptr<SermonImportCoordinator> sermon_import_;
    std::unique_ptr<SermonAuthoringCoordinator> sermon_authoring_;
    std::unique_ptr<SongAuthoringCoordinator> song_authoring_;
    std::unique_ptr<SongImportCoordinator> song_import_;
    std::unique_ptr<SlideInspectionCoordinator> slide_inspection_;
    std::unique_ptr<SlideMutationCoordinator> slide_mutation_;
};

}  // namespace shekinah::ui
