#include "shekinah/ui/main_window.hpp"

#include "content_feature_services.hpp"
#include "project_feature_services.hpp"
#include "shekinah/storage/project_session.hpp"
#include "shekinah/application/song_authoring.hpp"
#include "content_id_allocator.hpp"
#include "content_persistence_coordinator.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/reflow_editor_dialog.hpp"

namespace shekinah::ui {

void ShekinahWindow::create_song() {
    if (!project_services_->session().is_open()) {
        return;
    }
    auto* editor = new ReflowEditorDialog{this};
    editor->setAttribute(Qt::WA_DeleteOnClose);
    editor->load_song(project_services_->content().ids().allocate_song_id());
    editor->set_title(QStringLiteral("Untitled Song"));
    QObject::connect(editor, &QDialog::accepted, this, [this, editor] {
        const auto draft = editor->draft_song();
        if (!draft || !project_services_->session().is_open()) {
            return;
        }
        auto song = *draft;
        application::normalize_song_cue_ids(song);
        const auto saved = project_services_->content().persistence().save_song(song);
        if (saved) {
            library_dock_->add_song(*saved);
        }
    });
    editor->show();
}

}  // namespace shekinah::ui
