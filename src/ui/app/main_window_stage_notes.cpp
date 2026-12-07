#include "shekinah/ui/main_window.hpp"

#include "project_feature_services.hpp"
#include "stage_output_coordinator.hpp"
#include "shekinah/storage/project_session.hpp"

#include <QInputDialog>
#include <QMessageBox>

namespace shekinah::ui {

void ShekinahWindow::edit_stage_notes() {
    if (!project_open()) {
        return;
    }
    const auto loaded = project_services_->session().load_stage_notes();
    if (!loaded) {
        return;
    }
    bool accepted = false;
    const auto text = QInputDialog::getMultiLineText(
        this,
        QStringLiteral("Edit Stage Notes"),
        QStringLiteral("Notes for the confidence monitor:"),
        QString::fromStdString(loaded->text),
        &accepted);
    if (!accepted) {
        return;
    }
    const domain::StageNotes notes{text.toStdString()};
    const auto saved = project_services_->session().save_stage_notes(notes);
    if (!saved) {
        QMessageBox::warning(
            this, QStringLiteral("Stage notes failed"), QString::fromStdString(saved.error().message));
        return;
    }
    stage_output_services_->present_notes(text);
}

}  // namespace shekinah::ui
