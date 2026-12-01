#include "shekinah/application/playlist_selection_policy.hpp"

#include <algorithm>

namespace shekinah::application {

domain::Result<domain::PlaylistId> choose_playlist_after_delete(
    const std::vector<domain::Playlist>& playlists,
    const domain::PlaylistId& deleted_id) {
    const auto deleted = std::find_if(playlists.begin(), playlists.end(), [&](const auto& playlist) {
        return playlist.id == deleted_id;
    });
    if (deleted == playlists.end()) {
        return domain::Result<domain::PlaylistId>::fail(
            {domain::ErrorCode::not_found, "Playlist to delete was not found"});
    }

    if (playlists.size() < 2) {
        return domain::Result<domain::PlaylistId>::fail(
            {domain::ErrorCode::invalid_input, "At least one playlist must remain"});
    }

    const auto deleted_index = static_cast<std::size_t>(deleted - playlists.begin());
    const auto fallback_index = deleted_index == 0 ? 1 : deleted_index - 1;
    return domain::Result<domain::PlaylistId>::ok(playlists[fallback_index].id);
}

}  // namespace shekinah::application
