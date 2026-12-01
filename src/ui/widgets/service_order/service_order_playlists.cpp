#include "shekinah/ui/service_order_widget.hpp"

#include <utility>

namespace shekinah::ui {

void ServiceOrderWidget::set_playlists(std::vector<domain::Playlist> playlists) {
    playlists_ = std::move(playlists);
}

void ServiceOrderWidget::set_active_playlist(std::optional<domain::PlaylistId> playlist_id) {
    active_playlist_ = std::move(playlist_id);
}

}  // namespace shekinah::ui
