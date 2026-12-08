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

void ShekinahWindow::restore_project_backup() {
    const auto bundle = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Select Shekinah Backup Bundle"));
    if (bundle.isEmpty()) {
        return;
    }
    const auto target = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Restore Project To New Folder"),
        QStringLiteral("Restored Shekinah Project"),
        QStringLiteral("Project Directory (*)"));
    if (target.isEmpty()) {
        return;
    }
    shekinah::storage::ProjectBackupService service;
    const auto restored = service.restore_project(bundle.toStdString(), target.toStdString());
    if (!restored) {
        QMessageBox::warning(
            this, QStringLiteral("Restore failed"), QString::fromStdString(restored.error().message));
        return;
    }
    const auto opened = open_project(target.toStdString());
    if (!opened) {
        QMessageBox::warning(
            this, QStringLiteral("Restore opened with errors"), QString::fromStdString(opened.error().message));
        return;
    }
    QMessageBox::information(
        this,
        QStringLiteral("Backup restored"),
        QStringLiteral("The restored project is now open."));
}

}  // namespace shekinah::ui
