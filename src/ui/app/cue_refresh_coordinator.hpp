#pragma once

#include "shekinah/domain/model.hpp"
#include "main_window_cue_views.hpp"

#include <optional>

namespace shekinah::domain {
struct ContentRef;
}

namespace shekinah::ui {

class CuePresentationCoordinator;

struct CueRefreshProjection {
    main_window_internal::CueViewSet views;
    std::optional<QString> active_presentation_title;
};

class CueRefreshCoordinator final {
public:
    explicit CueRefreshCoordinator(CuePresentationCoordinator& cue_presentation) noexcept;

    [[nodiscard]] CueRefreshProjection refresh(
        const std::optional<domain::ContentRef>& selected_content) const;

private:
    CuePresentationCoordinator& cue_presentation_;
};

}  // namespace shekinah::ui
