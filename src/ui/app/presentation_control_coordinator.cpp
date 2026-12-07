#include "presentation_control_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"

namespace shekinah::ui {

PresentationControlCoordinator::PresentationControlCoordinator(
    application::PresentationService& presentation) noexcept
    : presentation_(presentation) {}

domain::Status PresentationControlCoordinator::select_service_item(
    const domain::ServiceOrderItemId& item_id) {
    return presentation_.select_service_item(item_id);
}

domain::Status PresentationControlCoordinator::take_live(const domain::CueId& cue) {
    const auto selected = presentation_.selected_item();
    if (!selected.has_value()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "There is no selected service-order item"});
    }
    return presentation_.take_live(selected->id, cue);
}

domain::Status PresentationControlCoordinator::previous() {
    return presentation_.previous();
}

domain::Status PresentationControlCoordinator::next() {
    return presentation_.next();
}

void PresentationControlCoordinator::clear() noexcept {
    presentation_.clear();
}

void PresentationControlCoordinator::clear_screen() noexcept {
    presentation_.clear_screen();
}

void PresentationControlCoordinator::clear_text_layer() noexcept {
    presentation_.clear_text_layer();
}

void PresentationControlCoordinator::black() noexcept {
    presentation_.black();
}

}  // namespace shekinah::ui
