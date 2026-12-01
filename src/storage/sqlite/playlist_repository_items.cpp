#include "internal/sqlite_playlist_repository.hpp"

#include <utility>

namespace shekinah::storage {

domain::Result<domain::PlaylistItem> SqlitePlaylistRepository::append_to_playlist(
    const domain::PlaylistId& playlist_id, domain::ContentRef content) {
    return service_orders_.append_to_order(playlist_id, std::move(content));
}

domain::Status SqlitePlaylistRepository::remove_from_playlist(
    const domain::PlaylistItemId& item_id) {
    return service_orders_.remove_from_order(item_id);
}

domain::Status SqlitePlaylistRepository::move_in_playlist(
    const domain::PlaylistItemId& item_id, std::int64_t target_ordinal) {
    return service_orders_.move_in_order(item_id, target_ordinal);
}

domain::Result<std::vector<domain::PlaylistItem>> SqlitePlaylistRepository::load_playlist(
    const domain::PlaylistId& playlist_id) const {
    return service_orders_.load_order(playlist_id);
}

}  // namespace shekinah::storage
