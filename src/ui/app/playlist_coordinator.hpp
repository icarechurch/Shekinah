#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class PlaylistCoordinator final {
public:
    explicit PlaylistCoordinator(storage::ProjectSession& session) noexcept;

    domain::Status ensure_default_playlist();
    domain::Result<std::vector<domain::Playlist>> list() const;
    domain::Result<domain::PlaylistId> create(std::string title);
    domain::Status validate_new_title(std::string title) const;
    domain::Status validate_rename_title(
        const domain::PlaylistId& id, std::string title) const;
    domain::Status rename(const domain::PlaylistId& id, std::string title);
    domain::Result<domain::PlaylistId> delete_playlist(const domain::PlaylistId& id);
    domain::Result<domain::PlaylistItem> append(domain::ContentRef content);
    domain::Status remove(const domain::PlaylistItemId& item_id);
    domain::Status move(const domain::PlaylistItemId& item_id, std::int64_t target_ordinal);
    [[nodiscard]] std::optional<domain::PlaylistId> active() const;
    domain::Status activate(const domain::PlaylistId& id);
    domain::Result<std::vector<domain::PlaylistItem>> load_active() const;

private:
    storage::ProjectSession& session_;
    std::optional<domain::PlaylistId> active_;
};

}  // namespace shekinah::ui
