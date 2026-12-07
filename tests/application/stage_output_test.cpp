#include <catch2/catch_test_macros.hpp>

#include "shekinah/application/stage_output.hpp"

using namespace shekinah::application;
using namespace shekinah::domain;

TEST_CASE("stage output snapshot mirrors current and next presentation details") {
    const ProgramState program{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"verse"}},
        true,
        true,
    };
    const LiveSlidePresentation live{
        "Goodness", "Verse", "You are good", std::nullopt, FitMode::cover, {}, std::nullopt,
        "Chorus", "All the time", 1, 2};

    const auto snapshot = build_stage_output_snapshot(program, live);

    REQUIRE(snapshot.mode == ProgramMode::cue);
    REQUIRE(snapshot.item_title == "Goodness");
    REQUIRE(snapshot.current_text == "You are good");
    REQUIRE(snapshot.next_section == "Chorus");
    REQUIRE(snapshot.next_summary == "All the time");
    REQUIRE(snapshot.slide_index == 1);
    REQUIRE(snapshot.total_slides == 2);
}

TEST_CASE("stage output snapshot hides current text when Program text layer is cleared") {
    const ProgramState program{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"verse"}},
        true,
        false,
    };
    LiveSlidePresentation live;
    live.item_title = "Goodness";
    live.section = "Verse";
    live.slide_text = "You are good";

    const auto snapshot = build_stage_output_snapshot(program, live);

    REQUIRE(snapshot.current_text.empty());
    REQUIRE_FALSE(snapshot.show_text);
}
