#include "shekinah/ui/library_dock_widget.hpp"

#include <QListWidget>

namespace shekinah::ui {

void LibraryDockWidget::setup_interactions() {
    QObject::connect(assets_, &QListWidget::currentRowChanged, this, [this](int) {
        update_action_states();
    });
    setup_song_interactions();
    setup_sermon_interactions();
    setup_media_interactions();
    setup_search_interactions();
}

}  // namespace shekinah::ui
