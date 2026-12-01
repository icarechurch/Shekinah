#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace shekinah::storage {

class PlaylistRepository {
public:
    virtual ~PlaylistRepository() = default;

    virtual domain::Result<std::vector<domain::Playlist>> list_playlists() const = 0;
    virtual domain::Status ensure_playlist(const domain::PlaylistId& id, std::string title) = 0;
    virtual domain::Result<domain::Playlist> create_playlist(
        const domain::PlaylistId& id, std::string title) = 0;
    virtual domain::Status rename_playlist(const domain::PlaylistId& id, std::string title) = 0;
    virtual domain::Status delete_playlist(const domain::PlaylistId& id) = 0;
    virtual domain::Result<domain::PlaylistItem> append_to_playlist(
        const domain::PlaylistId& playlist_id, domain::ContentRef content) = 0;
    virtual domain::Status remove_from_playlist(const domain::PlaylistItemId& item_id) = 0;
    virtual domain::Status move_in_playlist(
        const domain::PlaylistItemId& item_id, std::int64_t target_ordinal) = 0;
    virtual domain::Result<std::vector<domain::PlaylistItem>> load_playlist(
        const domain::PlaylistId& playlist_id) const = 0;
};

}  // namespace shekinah::storage
