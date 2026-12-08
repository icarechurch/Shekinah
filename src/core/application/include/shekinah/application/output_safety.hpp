#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

namespace shekinah::application {

class OutputSafetyController final {
public:
    [[nodiscard]] const domain::OutputSafetyState& state() const noexcept { return state_; }
    void set_locked(bool locked) noexcept { state_.locked = locked; }
    void toggle() noexcept { state_.locked = !state_.locked; }

    [[nodiscard]] domain::Status authorize(
        domain::OutputSafetyOperation operation) const;

private:
    domain::OutputSafetyState state_{};
};

}  // namespace shekinah::application
