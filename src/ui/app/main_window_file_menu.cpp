#include "shekinah/ui/main_window.hpp"

#include <QAction>
#include <QFileDialog>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>

#include "shekinah/storage/project_backup.hpp"

namespace shekinah::ui {

void ShekinahWindow::configure_file_menu() {
    auto* file_menu = menuBar()->addMenu(QStringLiteral("File"));
    auto* new_project_action = file_menu->addAction(QStringLiteral("New Project"));
    new_project_action->setObjectName(QStringLiteral("new-project"));
    new_project_action->setShortcut(QKeySequence::New);
    QObject::connect(new_project_action, &QAction::triggered, this, [this] {
        const auto root = QFileDialog::getExistingDirectory(this, QStringLiteral("Create or Open Project"));
        if (!root.isEmpty()) {
            open_project(root.toStdString());
        }
    });
    auto* open_project_action = file_menu->addAction(QStringLiteral("Open Project"));
    open_project_action->setObjectName(QStringLiteral("open-project"));
    open_project_action->setShortcut(QKeySequence::Open);
    QObject::connect(open_project_action, &QAction::triggered, this, [this] {
        const auto root = QFileDialog::getExistingDirectory(this, QStringLiteral("Open Project"));
        if (!root.isEmpty()) {
            open_project(root.toStdString());
        }
    });
    auto* close_project_action = file_menu->addAction(QStringLiteral("Close Project"));
    close_project_action->setObjectName(QStringLiteral("close-project"));
    QObject::connect(close_project_action, &QAction::triggered, this, [this] {
        close_project();
    });
    auto* export_backup_action = file_menu->addAction(QStringLiteral("Export Project Backup..."));
    export_backup_action->setObjectName(QStringLiteral("export-project-backup"));
    QObject::connect(export_backup_action, &QAction::triggered, this, [this] {
        export_project_backup();
    });
    auto* restore_backup_action = file_menu->addAction(QStringLiteral("Restore Project Backup..."));
    restore_backup_action->setObjectName(QStringLiteral("restore-project-backup"));
    QObject::connect(restore_backup_action, &QAction::triggered, this, [this] {
        restore_project_backup();
    });
}

}  // namespace shekinah::ui
