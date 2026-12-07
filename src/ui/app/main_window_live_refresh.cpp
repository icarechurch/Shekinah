#include "shekinah/ui/main_window.hpp"

#include "main_window_live_media.hpp"
#include "live_output_coordinator.hpp"
#include "operator_feature_services.hpp"
#include "stage_output_coordinator.hpp"
#include "shekinah/application/stage_output.hpp"

#include <utility>

namespace shekinah::ui {
using namespace main_window_internal;

void ShekinahWindow::present_live_media() {
    if (!operator_services_->live_media().ready()) {
        stage_output_services_->present(application::StageOutputSnapshot{});
        operator_services_->live_output().clear_preview();
        return;
    }
    const auto snapshot = operator_services_->live_media().resolve(presentation_.program());
    if (!snapshot.has_value()) {
        application::StageOutputSnapshot stage;
        stage.mode = presentation_.program().mode;
        stage.show_text = presentation_.program().show_text;
        stage_output_services_->present(std::move(stage));
        operator_services_->live_output().clear_output();
        return;
    }

    const auto& presented = snapshot->presentation;
    stage_output_services_->present(application::build_stage_output_snapshot(
        presentation_.program(), presented));
    operator_services_->live_output().present(
        *snapshot,
        QString::fromStdString(presented.slide_text),
        make_live_details(presented, snapshot->asset),
        presentation_.program().show_background,
        presentation_.program().show_text,
        live_media_admitted());
}

}  // namespace shekinah::ui
