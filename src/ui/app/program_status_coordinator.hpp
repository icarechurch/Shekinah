#pragma once

#include "shekinah/domain/model.hpp"

#include <optional>

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::ui {

struct ProgramStatusProjection {
    domain::ProgramState program;
    std::optional<domain::ContentRef> live_content;
    std::optional<domain::CueId> selected_live_cue;
};

class ProgramStatusCoordinator final {
public:
    explicit ProgramStatusCoordinator(application::PresentationService& presentation) noexcept;

    [[nodiscard]] ProgramStatusProjection project() const;

private:
    application::PresentationService& presentation_;
};

}  // namespace shekinah::ui
