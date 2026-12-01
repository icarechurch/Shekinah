#pragma once

#include <memory>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {

class CuePresentationCoordinator;
class CueRefreshCoordinator;
class OperatorPage;
class OperatorPageProjectionCoordinator;
class PresentationControlCoordinator;
class ProgramStatusCoordinator;
class PlaylistCoordinator;
class PlaylistRefreshCoordinator;
class ServiceOrderViewCoordinator;

namespace main_window_internal {
class LiveMediaCoordinator;
class LiveOutputCoordinator;
}

class OperatorFeatureServices final {
public:
    OperatorFeatureServices(storage::ProjectSession& session,
                            PlaylistCoordinator& playlists,
                            application::PresentationService& presentation,
                            OperatorPage& operator_page);
    ~OperatorFeatureServices();

    OperatorFeatureServices(const OperatorFeatureServices&) = delete;
    OperatorFeatureServices& operator=(const OperatorFeatureServices&) = delete;

    CueRefreshCoordinator& cue_refresh() noexcept;
    main_window_internal::LiveMediaCoordinator& live_media() noexcept;
    main_window_internal::LiveOutputCoordinator& live_output() noexcept;
    OperatorPageProjectionCoordinator& page_projection() noexcept;
    PlaylistRefreshCoordinator& playlist_refresh() noexcept;
    PresentationControlCoordinator& presentation_control() noexcept;
    ProgramStatusCoordinator& program_status() noexcept;

private:
    std::unique_ptr<CuePresentationCoordinator> cue_presentation_;
    std::unique_ptr<CueRefreshCoordinator> cue_refresh_;
    std::unique_ptr<ProgramStatusCoordinator> program_status_;
    std::unique_ptr<PresentationControlCoordinator> presentation_control_;
    std::unique_ptr<main_window_internal::LiveMediaCoordinator> live_media_;
    std::unique_ptr<PlaylistRefreshCoordinator> playlist_refresh_;
    std::unique_ptr<ServiceOrderViewCoordinator> service_order_view_;
    std::unique_ptr<main_window_internal::LiveOutputCoordinator> live_output_;
    std::unique_ptr<OperatorPageProjectionCoordinator> page_projection_;
};

}  // namespace shekinah::ui
