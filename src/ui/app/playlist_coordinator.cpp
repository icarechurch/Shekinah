#include "playlist_coordinator.hpp"

#include "shekinah/application/playlist_name_policy.hpp"
#include "shekinah/storage/project_session.hpp"

#include <algorithm>
#include <string>
#include <utility>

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

domain::Result<domain::PlaylistId> PlaylistCoordinator::create(std::string title) {
    const auto normalized = application::normalize_playlist_title(std::move(title));
    if (!normalized) {
        return domain::Result<domain::PlaylistId>::fail(normalized.error());
    }

    const auto playlists = session_.list_playlists();
    if (!playlists) {
        return domain::Result<domain::PlaylistId>::fail(playlists.error());
    }

    std::size_t candidate_number = 1;
    domain::PlaylistId candidate;
    while (true) {
        candidate = domain::PlaylistId{"playlist-" + std::to_string(candidate_number)};
        const auto used = std::find_if(
            playlists->begin(), playlists->end(), [&](const domain::Playlist& playlist) {
                return playlist.id == candidate;
            });
        if (used == playlists->end()) {
            break;
        }
        ++candidate_number;
    }

    const auto created = session_.create_playlist(candidate, normalized.value());
    if (!created) {
        return domain::Result<domain::PlaylistId>::fail(created.error());
    }
    const auto activated = activate(candidate);
    if (!activated) {
        return domain::Result<domain::PlaylistId>::fail(activated.error());
    }
    return domain::Result<domain::PlaylistId>::ok(std::move(candidate));
}

domain::Status PlaylistCoordinator::validate_new_title(std::string title) const {
    const auto playlists = session_.list_playlists();
    if (!playlists) {
        return domain::Status::fail(playlists.error());
    }
    return application::playlist_title_available(*playlists, title);
}

domain::Status PlaylistCoordinator::validate_rename_title(
    const domain::PlaylistId& id, std::string title) const {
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
    return application::playlist_title_available(*playlists, title, id);
}

domain::Status PlaylistCoordinator::rename(
    const domain::PlaylistId& id, std::string title) {
    const auto normalized = application::normalize_playlist_title(std::move(title));
    if (!normalized) {
        return domain::Status::fail(normalized.error());
    }
    const auto valid = validate_rename_title(id, normalized.value());
    if (!valid) {
        return valid;
    }
    return session_.rename_playlist(id, normalized.value());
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
