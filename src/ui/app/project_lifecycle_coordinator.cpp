#include "project_lifecycle_coordinator.hpp"

#include "content_id_allocator.hpp"
#include "playlist_coordinator.hpp"
#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_backup.hpp"
#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

ProjectLifecycleCoordinator::ProjectLifecycleCoordinator(
    storage::ProjectSession& session,
    application::PresentationService& presentation,
    PlaylistCoordinator& playlists,
    ContentIdAllocator& content_ids) noexcept
    : session_(session),
      presentation_(presentation),
      playlists_(playlists),
      content_ids_(content_ids) {}

domain::Status ProjectLifecycleCoordinator::open(const std::filesystem::path& root) {
    if (session_.is_open()) {
        storage::ProjectBackupService backup;
        (void)backup.autosave_project(session_.root());
    }
    const auto opened = session_.open(root);
    if (!opened) {
        return opened;
    }

    const auto playlist = playlists_.ensure_default_playlist();
    if (!playlist) {
        session_.close();
        return playlist;
    }
    content_ids_.reset();
    return domain::success();
}

void ProjectLifecycleCoordinator::close() noexcept {
    if (session_.is_open()) {
        storage::ProjectBackupService backup;
        (void)backup.autosave_project(session_.root());
    }
    session_.close();
    presentation_.reset();
}

}  // namespace shekinah::ui
