#include "shekinah/domain/presentation_engine.hpp"

#include <utility>

namespace shekinah::domain {

void PresentationEngine::select_content(ContentRef content) {
    selected_content_ = std::move(content);
}

void PresentationEngine::take_live(CueRef cue) {
    program_ = ProgramState{ProgramMode::cue, std::move(cue)};
}

void PresentationEngine::clear() noexcept {
    program_ = ProgramState{ProgramMode::clear, std::nullopt};
}

void PresentationEngine::clear_screen() noexcept {
    if (!program_.live_cue.has_value()) {
        clear();
        return;
    }
    program_.mode = ProgramMode::clear;
    program_.show_background = false;
}

void PresentationEngine::clear_text_layer() noexcept {
    if (!program_.live_cue.has_value()) {
        return;
    }
    program_.show_text = false;
    program_.mode = program_.show_background ? ProgramMode::cue : ProgramMode::clear;
}

void PresentationEngine::black() noexcept {
    program_ = ProgramState{ProgramMode::black, std::nullopt};
}

}  // namespace shekinah::domain
