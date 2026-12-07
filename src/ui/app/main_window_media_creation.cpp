#include "shekinah/ui/main_window.hpp"

#include "content_feature_services.hpp"
#include "content_id_allocator.hpp"
#include "project_feature_services.hpp"
#include "shekinah/storage/project_session.hpp"
#include "shekinah/ui/library_dock_widget.hpp"

#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>

namespace shekinah::ui {

void ShekinahWindow::create_media_cue(domain::AssetId asset) {
    if (!project_open()) {
        return;
    }
    const auto record = project_services_->session().load_asset(asset);
    if (!record) {
        return;
    }

    const auto default_title = std::filesystem::path{record->relative_path}.stem().string();
    bool accepted = false;
    const auto title = QInputDialog::getText(
        this,
        QStringLiteral("Create Media Cue"),
        QStringLiteral("Cue title:"),
        QLineEdit::Normal,
        QString::fromStdString(default_title),
        &accepted);
    if (!accepted || title.trimmed().isEmpty()) {
        return;
    }

    const auto media = project_services_->content().ids().allocate_media_id();
    const auto saved = project_services_->session().save_media(domain::MediaCue{
        media, title.trimmed().toStdString(), asset});
    if (!saved) {
        QMessageBox::warning(
            this, QStringLiteral("Media cue failed"), QString::fromStdString(saved.error().message));
        return;
    }
    refresh_library();
    library_dock_->show_media();
}

}  // namespace shekinah::ui
