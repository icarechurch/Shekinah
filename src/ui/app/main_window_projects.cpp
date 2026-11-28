#include "shekinah/ui/main_window.hpp"

#include "project_feature_services.hpp"
#include "shekinah/storage/project_session.hpp"
#include "project_operations_services.hpp"
#include "project_lifecycle_coordinator.hpp"

namespace shekinah::ui {

domain::Status ShekinahWindow::open_project(const std::filesystem::path& root) {
    const auto opened = project_services_->operations().lifecycle().open(root);
    if (!opened) {
        return opened;
    }

    refresh_library();
    refresh_service_order();
    return domain::success();
}

void ShekinahWindow::close_project() {
    project_services_->operations().lifecycle().close();
    refresh_library();
    refresh_service_order();
}

bool ShekinahWindow::project_open() const noexcept {
    return project_services_ != nullptr && project_services_->session().is_open();
}

const std::filesystem::path& ShekinahWindow::project_root() const noexcept {
    return project_services_->session().root();
}

}  // namespace shekinah::ui
