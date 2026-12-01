#include "playlist_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

#include <algorithm>

namespace shekinah::ui {
namespace {

const domain::PlaylistId kDefaultPlaylistId{"default-service"};

}  // namespace

PlaylistCoordinator::PlaylistCoordinator(storage::ProjectSession& session) noexcept
    : session_(session) {}

domain::Status PlaylistCoordinator::ensure_default_playlist() {
    const auto ensured = session_.ensure_playlist(kDefaultPlaylistId, "Service Order");
    if (!ensured) {
        return ensured;
    }
    active_ = kDefaultPlaylistId;
    return domain::success();
}

domain::Result<std::vector<domain::Playlist>> PlaylistCoordinator::list() const {
    return session_.list_playlists();
}

std::optional<domain::PlaylistId> PlaylistCoordinator::active() const {
    return active_;
}

domain::Status PlaylistCoordinator::activate(const domain::PlaylistId& id) {
    const auto playlists = session_.list_playlists();
    if (!playlists) {
        return domain::Status::fail(playlists.error());
    }

    const auto found = std::find_if(
        playlists->begin(), playlists->end(), [&](const domain::Playlist& playlist) {
            return playlist.id == id;
        });
    if (found == playlists->end()) {
        return domain::Status::fail(
            {domain::ErrorCode::not_found, "Playlist was not found"});
    }

    active_ = id;
    return domain::success();
}

domain::Result<std::vector<domain::PlaylistItem>> PlaylistCoordinator::load_active() const {
    if (!active_.has_value()) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(
            {domain::ErrorCode::invalid_input, "No playlist is active"});
    }
    return session_.load_playlist(*active_);
}

}  // namespace shekinah::ui
