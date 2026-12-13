#include "shekinah/ui/main_window.hpp"

#include "content_feature_services.hpp"
#include "project_feature_services.hpp"
#include "content_id_allocator.hpp"
#include "sermon_import_coordinator.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/sermon_editor_dialog.hpp"

#include <QDialog>
#include <QFileDialog>

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace shekinah::ui {

void ShekinahWindow::import_sermon_deck() {
    if (!project_open()) {
        return;
    }
    const auto paths = QFileDialog::getOpenFileNames(
        this, QStringLiteral("Import Sermon Deck"), {},
        QStringLiteral(
            "Media (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.tif *.tiff *.mp4 *.mov *.m4v *.webm *.mkv *.avi *.wmv);;All files (*)"));
    if (paths.isEmpty()) {
        return;
    }
    std::vector<std::filesystem::path> files;
    files.reserve(static_cast<std::size_t>(paths.size()));
    for (const auto& path : paths) {
        files.emplace_back(path.toStdString());
    }
    auto* editor = new SermonEditorDialog{this};
    editor->setAttribute(Qt::WA_DeleteOnClose);
    editor->set_title(QStringLiteral("Imported Sermon"));
    editor->set_files(std::move(files));
    QObject::connect(editor, &QDialog::accepted, this, [this, editor] {
        const auto imported = import_sermon_files(
            editor->files(), editor->title().toStdString(), true);
        if (imported) {
            library_dock_->add_sermon(*imported);
        }
    });
    editor->show();
}

domain::Result<domain::SermonDeck> ShekinahWindow::import_sermon_files(
    std::vector<std::filesystem::path> sources, std::string title, bool preserve_order) {
    if (!project_open()) {
        return domain::Result<domain::SermonDeck>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before importing sermons"});
    }
    return project_services_->content().sermon_import().import_files(
        project_services_->content().ids().allocate_sermon_id(), std::move(title),
        std::move(sources), preserve_order);
}

}  // namespace shekinah::ui
