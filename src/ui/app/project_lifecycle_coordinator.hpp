#pragma once

#include "shekinah/domain/result.hpp"

#include <filesystem>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {
class PlaylistCoordinator;
class ContentIdAllocator;

class ProjectLifecycleCoordinator final {
public:
    ProjectLifecycleCoordinator(storage::ProjectSession& session,
                                application::PresentationService& presentation,
                                PlaylistCoordinator& playlists,
                                ContentIdAllocator& content_ids) noexcept;

    [[nodiscard]] domain::Status open(const std::filesystem::path& root);
    void close() noexcept;

private:
    storage::ProjectSession& session_;
    application::PresentationService& presentation_;
    PlaylistCoordinator& playlists_;
    ContentIdAllocator& content_ids_;
};

}  // namespace shekinah::ui
