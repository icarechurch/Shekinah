#include "operator_feature_services.hpp"

#include "cue_presentation_coordinator.hpp"
#include "cue_refresh_coordinator.hpp"
#include "live_output_coordinator.hpp"
#include "main_window_live_media.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "presentation_control_coordinator.hpp"
#include "program_status_coordinator.hpp"
#include "project_feature_services.hpp"
#include "project_operations_services.hpp"
#include "service_order_refresh_coordinator.hpp"
#include "service_order_coordinator.hpp"
#include "service_order_view_coordinator.hpp"

#include "shekinah/ui/operator_page.hpp"

namespace shekinah::ui {

OperatorFeatureServices::OperatorFeatureServices(
    ProjectFeatureServices& project,
    application::PresentationService& presentation,
    OperatorPage& operator_page) {
    auto& session = project.session();
    cue_presentation_ = std::make_unique<CuePresentationCoordinator>(session);
    cue_refresh_ = std::make_unique<CueRefreshCoordinator>(*cue_presentation_);
    program_status_ = std::make_unique<ProgramStatusCoordinator>(presentation);
    presentation_control_ = std::make_unique<PresentationControlCoordinator>(presentation);
    live_media_ = std::make_unique<main_window_internal::LiveMediaCoordinator>(session);
    service_order_view_ =
        std::make_unique<ServiceOrderViewCoordinator>(session, presentation);
    service_order_refresh_ = std::make_unique<ServiceOrderRefreshCoordinator>(
        session, presentation, project.operations().service_order(), *service_order_view_);
    live_output_ =
        std::make_unique<main_window_internal::LiveOutputCoordinator>(operator_page);
    page_projection_ = std::make_unique<OperatorPageProjectionCoordinator>(operator_page);
}

OperatorFeatureServices::~OperatorFeatureServices() = default;

CueRefreshCoordinator& OperatorFeatureServices::cue_refresh() noexcept {
    return *cue_refresh_;
}

main_window_internal::LiveMediaCoordinator& OperatorFeatureServices::live_media() noexcept {
    return *live_media_;
}

main_window_internal::LiveOutputCoordinator& OperatorFeatureServices::live_output() noexcept {
    return *live_output_;
}

OperatorPageProjectionCoordinator& OperatorFeatureServices::page_projection() noexcept {
    return *page_projection_;
}

PresentationControlCoordinator& OperatorFeatureServices::presentation_control() noexcept {
    return *presentation_control_;
}

ProgramStatusCoordinator& OperatorFeatureServices::program_status() noexcept {
    return *program_status_;
}

ServiceOrderRefreshCoordinator& OperatorFeatureServices::service_order_refresh() noexcept {
    return *service_order_refresh_;
}

}  // namespace shekinah::ui
