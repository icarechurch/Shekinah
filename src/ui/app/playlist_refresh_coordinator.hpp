#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/ui/service_order_view.hpp"

#include <optional>
#include <vector>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class PlaylistCoordinator;
class ServiceOrderViewCoordinator;

enum class PlaylistRefreshMode { project_open, preserve_program };

struct PlaylistRefreshProjection {
    std::vector<domain::Playlist> playlists;
    std::optional<domain::PlaylistId> active_playlist;
    std::vector<ServiceOrderView> views;
    bool select_first{false};
};

class PlaylistRefreshCoordinator final {
public:
    PlaylistRefreshCoordinator(storage::ProjectSession& session,
                               application::PresentationService& presentation,
                               PlaylistCoordinator& playlists,
                               ServiceOrderViewCoordinator& view_coordinator) noexcept;

    [[nodiscard]] PlaylistRefreshProjection refresh(PlaylistRefreshMode mode);

private:
    storage::ProjectSession& session_;
    application::PresentationService& presentation_;
    PlaylistCoordinator& playlists_;
    ServiceOrderViewCoordinator& view_coordinator_;
};

}  // namespace shekinah::ui
