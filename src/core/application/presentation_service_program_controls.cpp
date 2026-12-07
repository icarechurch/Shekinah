#include "shekinah/application/presentation_service.hpp"

namespace shekinah::application {

void PresentationService::clear() noexcept {
    program_ = domain::ProgramState{domain::ProgramMode::clear, std::nullopt};
}

void PresentationService::clear_screen() noexcept {
    if (!program_.live_cue.has_value()) {
        clear();
        return;
    }
    program_.mode = domain::ProgramMode::clear;
    program_.show_background = false;
}

void PresentationService::clear_text_layer() noexcept {
    if (!program_.live_cue.has_value()) {
        return;
    }
    program_.show_text = false;
    program_.mode = program_.show_background ? domain::ProgramMode::cue : domain::ProgramMode::clear;
}

void PresentationService::black() noexcept {
    program_ = domain::ProgramState{domain::ProgramMode::black, std::nullopt};
}

}  // namespace shekinah::application
