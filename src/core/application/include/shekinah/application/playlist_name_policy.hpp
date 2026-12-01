#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace shekinah::application {

domain::Result<std::string> normalize_playlist_title(std::string title);

domain::Status playlist_title_available(
    const std::vector<domain::Playlist>& playlists,
    std::string_view title,
    std::optional<domain::PlaylistId> excluded_id = std::nullopt);

}  // namespace shekinah::application
