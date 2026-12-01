#include "shekinah/ui/operator_page.hpp"

#include "shekinah/ui/service_order_widget.hpp"

namespace shekinah::ui {

void OperatorPage::set_playlists(std::vector<domain::Playlist> playlists) {
    service_order_->set_playlists(std::move(playlists));
}

void OperatorPage::set_active_playlist(std::optional<domain::PlaylistId> playlist_id) {
    service_order_->set_active_playlist(std::move(playlist_id));
}

void OperatorPage::set_new_playlist_handler(std::function<void()> handler) {
    service_order_->set_new_playlist_handler(std::move(handler));
}

void OperatorPage::set_playlist_selection_handler(
    std::function<void(domain::PlaylistId)> handler) {
    service_order_->set_playlist_selection_handler(std::move(handler));
}

void OperatorPage::set_playlist_rename_handler(
    std::function<void(domain::PlaylistId)> handler) {
    service_order_->set_playlist_rename_handler(std::move(handler));
}

void OperatorPage::set_playlist_delete_handler(
    std::function<void(domain::PlaylistId)> handler) {
    service_order_->set_playlist_delete_handler(std::move(handler));
}

}  // namespace shekinah::ui
