#include "shekinah/ui/main_window.hpp"

#include "main_window_live_media.hpp"
#include "live_output_coordinator.hpp"
#include "operator_feature_services.hpp"

namespace shekinah::ui {
using namespace main_window_internal;

void ShekinahWindow::present_live_media() {
    if (!operator_services_->live_media().ready()) {
        operator_services_->live_output().clear_preview();
        return;
    }
    const auto snapshot = operator_services_->live_media().resolve(presentation_.program());
    if (!snapshot.has_value()) {
        operator_services_->live_output().clear_output();
        return;
    }

    const auto& presented = snapshot->presentation;
    operator_services_->live_output().present(
        *snapshot,
        QString::fromStdString(presented.slide_text),
        make_live_details(presented, snapshot->asset),
        presentation_.program().show_background,
        presentation_.program().show_text,
        live_media_admitted());
}

}  // namespace shekinah::ui
