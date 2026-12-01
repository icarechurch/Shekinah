#include "shekinah/application/playlist_name_policy.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace shekinah::application {
namespace {

domain::Error invalid_title(std::string message) {
    return {domain::ErrorCode::invalid_input, std::move(message)};
}

std::string fold_ascii(std::string_view value) {
    std::string folded;
    folded.reserve(value.size());
    for (const unsigned char character : value) {
        folded.push_back(static_cast<char>(std::tolower(character)));
    }
    return folded;
}

}  // namespace

domain::Result<std::string> normalize_playlist_title(std::string title) {
    const auto first = std::find_if_not(title.begin(), title.end(), [](const char character) {
        return std::isspace(static_cast<unsigned char>(character)) != 0;
    });
    const auto last = std::find_if_not(title.rbegin(), title.rend(), [](const char character) {
        return std::isspace(static_cast<unsigned char>(character)) != 0;
    }).base();

    if (first >= last) {
        return domain::Result<std::string>::fail(
            invalid_title("Playlist title cannot be blank"));
    }

    return domain::Result<std::string>::ok(std::string(first, last));
}

domain::Status playlist_title_available(
    const std::vector<domain::Playlist>& playlists,
    std::string_view title,
    std::optional<domain::PlaylistId> excluded_id) {
    const auto normalized = normalize_playlist_title(std::string(title));
    if (!normalized) {
        return domain::Status::fail(normalized.error());
    }

    const auto folded_title = fold_ascii(normalized.value());
    const auto duplicate = std::find_if(playlists.begin(), playlists.end(), [&](const auto& playlist) {
        return (!excluded_id.has_value() || playlist.id != *excluded_id) &&
               fold_ascii(playlist.title) == folded_title;
    });
    if (duplicate != playlists.end()) {
        return domain::Status::fail(invalid_title("Playlist title already exists"));
    }

    return domain::success();
}

}  // namespace shekinah::application
