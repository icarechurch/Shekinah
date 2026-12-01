#include "internal/sqlite_playlist_repository.hpp"

namespace shekinah::storage {

domain::Status SqlitePlaylistRepository::rename_playlist(
    const domain::PlaylistId&, std::string) {
    return domain::Status::fail(
        {domain::ErrorCode::invalid_input, "Playlist rename is not implemented"});
}

domain::Status SqlitePlaylistRepository::delete_playlist(const domain::PlaylistId&) {
    return domain::Status::fail(
        {domain::ErrorCode::invalid_input, "Playlist deletion is not implemented"});
}

}  // namespace shekinah::storage
