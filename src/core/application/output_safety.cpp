#include "shekinah/application/output_safety.hpp"

namespace shekinah::application {

domain::Status OutputSafetyController::authorize(
    domain::OutputSafetyOperation operation) const {
    if (!state_.locked) {
        return domain::success();
    }
    const auto operation_name = operation == domain::OutputSafetyOperation::blackout
                                    ? "blackout"
                                    : operation == domain::OutputSafetyOperation::clear_text_layer
                                          ? "clear text layer"
                                          : "clear screen";
    return domain::Status::fail(
        {domain::ErrorCode::output_locked,
         std::string{"Output safety lock prevents "} + operation_name});
}

}  // namespace shekinah::application
