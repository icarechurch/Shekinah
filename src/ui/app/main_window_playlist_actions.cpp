#include "shekinah/ui/main_window.hpp"

#include "playlist_coordinator.hpp"
#include "playlist_refresh_coordinator.hpp"
#include "project_feature_services.hpp"
#include "project_operations_services.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/playlist_name_dialog.hpp"
#include "shekinah/ui/service_order_widget.hpp"

#include <QDialogButtonBox>
#include <QMessageBox>

#include <algorithm>
#include <optional>
#include <utility>

namespace shekinah::ui {

void ShekinahWindow::create_playlist() {
    if (!project_open()) {
        return;
    }

    auto* dialog = new PlaylistNameDialog{this};
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("New Playlist"));
    dialog->set_validator([this](QString title) -> std::optional<QString> {
        const auto valid = project_services_->operations().playlists().validate_new_title(
            title.toStdString());
        if (!valid) {
            return QString::fromStdString(valid.error().message);
        }
        return std::nullopt;
    });
    QObject::connect(dialog, &QDialog::accepted, this, [this, dialog] {
        const auto created = project_services_->operations().playlists().create(
            dialog->title().toStdString());
        if (created) {
            refresh_playlist(PlaylistRefreshMode::preserve_program);
        }
    });
    dialog->show();
}

void ShekinahWindow::select_playlist(domain::PlaylistId id) {
    if (!project_open()) {
        return;
    }
    if (project_services_->operations().playlists().activate(id)) {
        refresh_playlist(PlaylistRefreshMode::preserve_program);
    }
}

void ShekinahWindow::rename_playlist(domain::PlaylistId id) {
    if (!project_open()) {
        return;
    }

    const auto& playlists = operator_page_->service_order_widget()->playlists();
    const auto found = std::find_if(
        playlists.begin(), playlists.end(), [&](const domain::Playlist& playlist) {
            return playlist.id == id;
        });
    if (found == playlists.end()) {
        return;
    }

    auto* dialog = new PlaylistNameDialog{this};
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Rename Playlist"));
    dialog->set_title(QString::fromStdString(found->title));
    dialog->set_validator([this, id](QString title) -> std::optional<QString> {
        const auto valid = project_services_->operations().playlists().validate_rename_title(
            id, title.toStdString());
        if (!valid) {
            return QString::fromStdString(valid.error().message);
        }
        return std::nullopt;
    });
    QObject::connect(dialog, &QDialog::accepted, this, [this, dialog, id] {
        if (project_services_->operations().playlists().rename(
                id, dialog->title().toStdString())) {
            refresh_playlist(PlaylistRefreshMode::preserve_program);
        }
    });
    dialog->show();
}

void ShekinahWindow::delete_playlist(domain::PlaylistId id) {
    if (!project_open()) {
        return;
    }

    const auto& playlists = operator_page_->service_order_widget()->playlists();
    if (playlists.size() <= 1) {
        return;
    }

    const auto answer = QMessageBox::question(
        this, QStringLiteral("Delete playlist?"),
        QStringLiteral("Delete this playlist? Its reusable content will remain in the Library."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    const auto deleted = project_services_->operations().playlists().delete_playlist(id);
    if (deleted && project_services_->operations().playlists().activate(*deleted)) {
        refresh_playlist(PlaylistRefreshMode::preserve_program);
    }
}

}  // namespace shekinah::ui
