#include "shekinah/ui/main_window.hpp"

#include "project_feature_services.hpp"
#include "library_catalog_coordinator.hpp"
#include "shekinah/ui/library_dock_widget.hpp"

namespace shekinah::ui {

void ShekinahWindow::refresh_library() {
    project_services_->library_catalog().refresh(*library_dock_);
}

}  // namespace shekinah::ui
