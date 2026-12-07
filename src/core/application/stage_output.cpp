#include "shekinah/application/stage_output.hpp"

namespace shekinah::application {

StageOutputSnapshot build_stage_output_snapshot(
    const domain::ProgramState& program,
    const LiveSlidePresentation& presentation) {
    return StageOutputSnapshot{
        program.mode,
        presentation.item_title,
        presentation.section,
        program.show_text ? presentation.slide_text : std::string{},
        presentation.next_section,
        presentation.next_summary,
        presentation.slide_index,
        presentation.total_slides,
        program.show_text,
    };
}

}  // namespace shekinah::application
