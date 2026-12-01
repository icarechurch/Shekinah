#include "playlist_coordinator.hpp"

#include "shekinah/application/playlist_name_policy.hpp"
#include "shekinah/application/playlist_selection_policy.hpp"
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

domain::Result<domain::PlaylistId> PlaylistCoordinator::delete_playlist(
    const domain::PlaylistId& id) {
    const auto playlists = session_.list_playlists();
    if (!playlists) {
        return domain::Result<domain::PlaylistId>::fail(playlists.error());
    }
    const auto deleted = std::find_if(
        playlists->begin(), playlists->end(), [&](const domain::Playlist& playlist) {
            return playlist.id == id;
        });
    if (deleted == playlists->end()) {
        return domain::Result<domain::PlaylistId>::fail(
            {domain::ErrorCode::not_found, "Playlist was not found"});
    }

    const auto fallback = application::choose_playlist_after_delete(*playlists, id);
    if (!fallback) {
        return domain::Result<domain::PlaylistId>::fail(fallback.error());
    }

    const auto deleted_from_storage = session_.delete_playlist(id);
    if (!deleted_from_storage) {
        return domain::Result<domain::PlaylistId>::fail(deleted_from_storage.error());
    }

    const auto next_active = active_.has_value() && *active_ != id ? *active_ : *fallback;
    if (active_.has_value() && *active_ == id) {
        active_ = next_active;
    } else if (!active_.has_value()) {
        active_ = next_active;
    }
    return domain::Result<domain::PlaylistId>::ok(next_active);
}

domain::Result<domain::PlaylistItem> PlaylistCoordinator::append(domain::ContentRef content) {
    if (!active_.has_value()) {
        return domain::Result<domain::PlaylistItem>::fail(
            {domain::ErrorCode::invalid_input, "No playlist is active"});
    }
    return session_.append_to_playlist(*active_, std::move(content));
}

domain::Status PlaylistCoordinator::remove(const domain::PlaylistItemId& item_id) {
    if (!active_.has_value()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "No playlist is active"});
    }
    const auto items = load_active();
    if (!items) {
        return domain::Status::fail(items.error());
    }
    const auto found = std::find_if(
        items->begin(), items->end(), [&](const domain::PlaylistItem& item) {
            return item.id == item_id;
        });
    if (found == items->end()) {
        return domain::Status::fail(
            {domain::ErrorCode::not_found, "Playlist item was not found"});
    }
    return session_.remove_playlist_item(item_id);
}

domain::Status PlaylistCoordinator::move(
    const domain::PlaylistItemId& item_id, std::int64_t target_ordinal) {
    if (!active_.has_value()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "No playlist is active"});
    }
    const auto items = load_active();
    if (!items) {
        return domain::Status::fail(items.error());
    }
    const auto found = std::find_if(
        items->begin(), items->end(), [&](const domain::PlaylistItem& item) {
            return item.id == item_id;
        });
    if (found == items->end()) {
        return domain::Status::fail(
            {domain::ErrorCode::not_found, "Playlist item was not found"});
    }
    return session_.move_playlist_item(item_id, target_ordinal);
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
