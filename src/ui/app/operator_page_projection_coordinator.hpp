#pragma once

#include "cue_refresh_coordinator.hpp"
#include "playlist_refresh_coordinator.hpp"
#include "program_status_coordinator.hpp"
#include "service_order_refresh_coordinator.hpp"

namespace shekinah::ui {

class OperatorPage;

class OperatorPageProjectionCoordinator final {
public:
    explicit OperatorPageProjectionCoordinator(OperatorPage& page) noexcept;

    void apply_cues(CueRefreshProjection projection) const;
    void apply_playlist(PlaylistRefreshProjection projection) const;
    void apply_service_order(ServiceOrderRefreshProjection projection) const;
    void apply_program_status(ProgramStatusProjection projection) const;

private:
    OperatorPage& page_;
};

}  // namespace shekinah::ui
