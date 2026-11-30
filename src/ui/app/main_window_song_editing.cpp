#include "shekinah/ui/main_window.hpp"

#include "content_feature_services.hpp"
#include "project_feature_services.hpp"
#include "song_authoring_coordinator.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/reflow_editor_dialog.hpp"

namespace shekinah::ui {

void ShekinahWindow::edit_song(const domain::SongId& id) {
    const auto edit_state = project_services_->content().song_authoring().load_for_edit(id);
    if (!edit_state.has_value()) {
        return;
    }

    auto* editor = new ReflowEditorDialog{this};
    editor->setAttribute(Qt::WA_DeleteOnClose);
    editor->load_song(edit_state->existing.id);
    editor->set_title(QString::fromStdString(edit_state->existing.title));
    editor->set_lyrics_transition(edit_state->existing.default_lyrics_transition);
    editor->set_reflow_document(edit_state->reflow);
    QObject::connect(editor, &QDialog::accepted, this, [this, editor, existing = edit_state->existing] {
        const auto draft = editor->draft_song();
        if (!draft) {
            return;
        }
        const auto saved =
            project_services_->content().song_authoring().save_edited_song(*draft, existing);
        if (saved) {
            refresh_library();
            refresh_cues();
            update_program_status();
        }
    });
    editor->show();
}

}  // namespace shekinah::ui
