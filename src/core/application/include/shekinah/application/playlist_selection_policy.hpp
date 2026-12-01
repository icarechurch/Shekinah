#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <vector>

namespace shekinah::application {

domain::Result<domain::PlaylistId> choose_playlist_after_delete(
    const std::vector<domain::Playlist>& playlists,
    const domain::PlaylistId& deleted_id);

}  // namespace shekinah::application
