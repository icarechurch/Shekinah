#include "shekinah/ui/operator_page.hpp"

#include "shekinah/ui/service_order_widget.hpp"

namespace shekinah::ui {

void OperatorPage::set_playlists(std::vector<domain::Playlist> playlists) {
    service_order_->set_playlists(std::move(playlists));
}

void OperatorPage::set_active_playlist(std::optional<domain::PlaylistId> playlist_id) {
    service_order_->set_active_playlist(std::move(playlist_id));
}

}  // namespace shekinah::ui
