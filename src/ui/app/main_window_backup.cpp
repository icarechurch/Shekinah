#include "shekinah/ui/main_window.hpp"

#include "shekinah/storage/project_backup.hpp"

#include <QFileDialog>
#include <QMessageBox>

namespace shekinah::ui {

void ShekinahWindow::export_project_backup() {
    if (!project_open()) {
        return;
    }
    const auto suggested = QString::fromStdString(project_root().filename().string()) +
                           QStringLiteral(".shekinah-backup");
    const auto selected = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Export Project Backup"),
        suggested,
        QStringLiteral("Shekinah Backup Directory (*)"));
    if (selected.isEmpty()) {
        return;
    }
    shekinah::storage::ProjectBackupService service;
    const auto exported = service.export_project(project_root(), selected.toStdString());
    if (!exported) {
        QMessageBox::warning(
            this, QStringLiteral("Backup failed"), QString::fromStdString(exported.error().message));
        return;
    }
    QMessageBox::information(
        this,
        QStringLiteral("Backup exported"),
        QStringLiteral("The project backup was exported successfully."));
}

}  // namespace shekinah::ui
