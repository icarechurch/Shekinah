#pragma once

#include "shekinah/application/live_slide_presenter.hpp"
#include "shekinah/domain/model.hpp"

#include <string>

namespace shekinah::application {

struct StageOutputSnapshot {
    domain::ProgramMode mode{domain::ProgramMode::clear};
    std::string item_title;
    std::string section;
    std::string current_text;
    std::string next_section;
    std::string next_summary;
    int slide_index{0};
    int total_slides{0};
    bool show_text{true};
};

[[nodiscard]] StageOutputSnapshot build_stage_output_snapshot(
    const domain::ProgramState& program,
    const LiveSlidePresentation& presentation);

}  // namespace shekinah::application
