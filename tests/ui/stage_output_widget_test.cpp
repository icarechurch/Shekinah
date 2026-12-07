#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QLabel>

#include "shekinah/ui/stage_output_widget.hpp"

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_stage_output_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("stage output widget renders current, next, and notes projections") {
    ensure_qapplication();
    shekinah::ui::StageOutputWidget widget;
    shekinah::application::StageOutputSnapshot snapshot;
    snapshot.mode = shekinah::domain::ProgramMode::cue;
    snapshot.item_title = "Goodness";
    snapshot.section = "Verse";
    snapshot.current_text = "You are good";
    snapshot.next_section = "Chorus";
    snapshot.next_summary = "All the time";
    snapshot.slide_index = 1;
    snapshot.total_slides = 2;
    widget.set_snapshot(snapshot);
    widget.set_notes(QStringLiteral("Repeat chorus"));

    REQUIRE(widget.findChild<QLabel*>(QStringLiteral("stage-mode"))->text() == "LIVE");
    REQUIRE(widget.findChild<QLabel*>(QStringLiteral("stage-current-text"))->text() ==
            "You are good");
    REQUIRE(widget.findChild<QLabel*>(QStringLiteral("stage-next"))->text().contains("Chorus"));
    REQUIRE(widget.findChild<QLabel*>(QStringLiteral("stage-counter"))->text() == "Slide 1 / 2");
    REQUIRE(widget.findChild<QLabel*>(QStringLiteral("stage-notes"))->text().contains(
        "Repeat chorus"));
}
