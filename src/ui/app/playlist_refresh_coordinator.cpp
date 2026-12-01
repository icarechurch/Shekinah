#include "playlist_refresh_coordinator.hpp"

#include "playlist_coordinator.hpp"
#include "service_order_view_coordinator.hpp"
#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

PlaylistRefreshCoordinator::PlaylistRefreshCoordinator(
    storage::ProjectSession& session,
    application::PresentationService& presentation,
    PlaylistCoordinator& playlists,
    ServiceOrderViewCoordinator& view_coordinator) noexcept
    : session_(session),
      presentation_(presentation),
      playlists_(playlists),
      view_coordinator_(view_coordinator) {}

PlaylistRefreshProjection PlaylistRefreshCoordinator::refresh(PlaylistRefreshMode mode) {
    PlaylistRefreshProjection projection;
    if (!session_.is_open()) {
        if (mode == PlaylistRefreshMode::project_open) {
            presentation_.reset();
        }
        return projection;
    }

    const auto playlists = playlists_.list();
    if (!playlists) {
        if (mode == PlaylistRefreshMode::project_open) {
            presentation_.reset();
        }
        return projection;
    }
    projection.playlists = *playlists;
    projection.active_playlist = playlists_.active();

    if (mode == PlaylistRefreshMode::project_open) {
        presentation_.reset();
    }

    if (!projection.active_playlist.has_value()) {
        return projection;
    }

    const auto items = playlists_.load_active();
    if (!items) {
        return projection;
    }

    projection.views = view_coordinator_.make_views(*items, presentation_.program());
    if (!presentation_.set_service_order(*items)) {
        projection.views.clear();
        return projection;
    }
    projection.select_first = mode == PlaylistRefreshMode::project_open && !items->empty();
    return projection;
}

}  // namespace shekinah::ui
