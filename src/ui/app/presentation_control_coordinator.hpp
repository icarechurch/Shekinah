#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

namespace shekinah::application {
class PresentationService;
}

namespace shekinah::ui {

class PresentationControlCoordinator final {
public:
    explicit PresentationControlCoordinator(application::PresentationService& presentation) noexcept;

    [[nodiscard]] domain::Status select_service_item(const domain::ServiceOrderItemId& item_id);
    [[nodiscard]] domain::Status take_live(const domain::CueId& cue);
    [[nodiscard]] domain::Status previous();
    [[nodiscard]] domain::Status next();
    void clear() noexcept;
    void clear_screen() noexcept;
    void clear_text_layer() noexcept;
    void black() noexcept;

private:
    application::PresentationService& presentation_;
};

}  // namespace shekinah::ui
