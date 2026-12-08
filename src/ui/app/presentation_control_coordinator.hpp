#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"
#include "shekinah/application/output_safety.hpp"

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
    [[nodiscard]] domain::Status clear_screen();
    [[nodiscard]] domain::Status clear_text_layer();
    [[nodiscard]] domain::Status black();
    [[nodiscard]] application::OutputSafetyController& output_safety() noexcept {
        return output_safety_;
    }
    [[nodiscard]] const application::OutputSafetyController& output_safety() const noexcept {
        return output_safety_;
    }

private:
    application::PresentationService& presentation_;
    application::OutputSafetyController output_safety_;
};

}  // namespace shekinah::ui
