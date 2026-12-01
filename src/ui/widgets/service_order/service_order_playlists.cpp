#include "shekinah/ui/service_order_widget.hpp"

#include <QComboBox>
#include <QPushButton>
#include <QSignalBlocker>

#include <utility>

namespace shekinah::ui {

void ServiceOrderWidget::set_playlists(std::vector<domain::Playlist> playlists) {
    playlists_ = std::move(playlists);
    const QSignalBlocker blocker{playlist_selector_};
    playlist_selector_->clear();
    for (const auto& playlist : playlists_) {
        playlist_selector_->addItem(QString::fromStdString(playlist.title),
                                    QString::fromStdString(playlist.id.value));
    }
    update_playlist_controls_state();
}

void ServiceOrderWidget::set_active_playlist(std::optional<domain::PlaylistId> playlist_id) {
    active_playlist_ = std::move(playlist_id);
    const QSignalBlocker blocker{playlist_selector_};
    const QString active_id = active_playlist_.has_value()
                                  ? QString::fromStdString(active_playlist_->value)
                                  : QString{};
    playlist_selector_->setCurrentIndex(playlist_selector_->findData(active_id));
    update_playlist_controls_state();
}

void ServiceOrderWidget::update_playlist_controls_state() {
    playlist_rename_button_->setEnabled(active_playlist_.has_value());
    playlist_delete_button_->setEnabled(playlists_.size() > 1 && active_playlist_.has_value());
}

}  // namespace shekinah::ui
