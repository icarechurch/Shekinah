#pragma once

#include "shekinah/storage/playlist_repository.hpp"
#include "shekinah/storage/project_store.hpp"

namespace shekinah::storage {

class SqlitePlaylistRepository final : public PlaylistRepository {
public:
    explicit SqlitePlaylistRepository(ProjectStore& store)
        : store_(store) {}

    domain::Result<std::vector<domain::Playlist>> list_playlists() const override;
    domain::Status ensure_playlist(const domain::PlaylistId& id, std::string title) override;
    domain::Result<domain::Playlist> create_playlist(
        const domain::PlaylistId& id, std::string title) override;
    domain::Status rename_playlist(const domain::PlaylistId& id, std::string title) override;
    domain::Status delete_playlist(const domain::PlaylistId& id) override;
    domain::Result<domain::PlaylistItem> append_to_playlist(
        const domain::PlaylistId& playlist_id, domain::ContentRef content) override;
    domain::Status remove_from_playlist(const domain::PlaylistItemId& item_id) override;
    domain::Status move_in_playlist(
        const domain::PlaylistItemId& item_id, std::int64_t target_ordinal) override;
    domain::Result<std::vector<domain::PlaylistItem>> load_playlist(
        const domain::PlaylistId& playlist_id) const override;

private:
    ProjectStore& store_;
};

}  // namespace shekinah::storage
