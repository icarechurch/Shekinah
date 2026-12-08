#include "shekinah/ui/main_window.hpp"

#include "project_feature_services.hpp"
#include "operator_feature_services.hpp"
#include "playlist_coordinator.hpp"
#include "presentation_control_coordinator.hpp"
#include "project_operations_services.hpp"
#include "service_order_coordinator.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"

#include <QStatusBar>

namespace shekinah::ui {

void ShekinahWindow::configure_operator() {
    operator_page_->set_service_order_selection_handler([this](domain::ServiceOrderItemId item_id) {
        if (operator_services_->presentation_control().select_service_item(item_id)) {
            refresh_cues();
            update_program_status();
        }
    });
    operator_page_->set_service_order_move_handler(
        [this](domain::ServiceOrderItemId item_id, std::int64_t target_ordinal) {
            if (project_services_->operations().playlists().move(item_id, target_ordinal)) {
                refresh_service_order();
            }
        });
    operator_page_->set_take_live_handler([this](domain::CueId cue) {
        if (operator_services_->presentation_control().take_live(cue)) {
            update_program_status();
        }
    });
    operator_page_->set_background_handler([this](domain::CueId cue) { choose_background(cue); });
    operator_page_->set_previous_handler([this] {
        if (operator_services_->presentation_control().previous()) {
            update_program_status();
        }
    });
    operator_page_->set_next_handler([this] {
        if (operator_services_->presentation_control().next()) {
            update_program_status();
        }
    });
    operator_page_->set_clear_handler([this] {
        const auto result = operator_services_->presentation_control().clear_screen();
        if (result) {
            update_program_status();
        } else {
            statusBar()->showMessage(QString::fromStdString(result.error().message), 5000);
        }
    });
    operator_page_->set_black_handler([this] {
        const auto result = operator_services_->presentation_control().black();
        if (result) {
            update_program_status();
        } else {
            statusBar()->showMessage(QString::fromStdString(result.error().message), 5000);
        }
    });
    operator_page_->set_inspect_live_handler([this] {
        const auto& program = presentation_.program();
        if (program.live_cue.has_value()) {
            show_inspector(program.live_cue->cue);
        }
    });
    operator_page_->set_choose_background_handler([this] {
        const auto& program = presentation_.program();
        if (program.live_cue.has_value()) {
            choose_background(program.live_cue->cue);
        }
    });
    configure_operator_output_handlers();
}

}  // namespace shekinah::ui
