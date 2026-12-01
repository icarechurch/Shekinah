#include "shekinah/ui/main_window.hpp"

#include "operator_feature_services.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "playlist_refresh_coordinator.hpp"
#include "service_order_refresh_coordinator.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/service_order_widget.hpp"

#include <utility>

namespace shekinah::ui {

void ShekinahWindow::refresh_playlist(PlaylistRefreshMode mode) {
    auto playlist_projection = operator_services_->playlist_refresh().refresh(mode);
    const bool has_items = !playlist_projection.views.empty();
    ServiceOrderRefreshProjection projection{
        std::move(playlist_projection.views), playlist_projection.select_first};
    operator_services_->page_projection().apply_service_order(std::move(projection));
    if (mode == PlaylistRefreshMode::preserve_program) {
        if (presentation_.selected_item().has_value()) {
            refresh_cues();
        } else if (has_items) {
            operator_page_->service_order_widget()->select_row(0);
        }
    }
    update_program_status();
}

void ShekinahWindow::refresh_service_order() {
    refresh_playlist(PlaylistRefreshMode::preserve_program);
}

}  // namespace shekinah::ui
