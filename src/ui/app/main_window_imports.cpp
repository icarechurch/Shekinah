#include "shekinah/ui/main_window.hpp"

#include "project_feature_services.hpp"
#include "content_id_allocator.hpp"
#include "song_import_coordinator.hpp"

namespace shekinah::ui {

domain::Result<domain::Song> ShekinahWindow::import_song_file(
    const std::filesystem::path& source) {
    return project_services_->song_import().import_file(
        project_services_->content_ids().allocate_song_id(), source);
}

}  // namespace shekinah::ui

