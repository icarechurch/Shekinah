#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>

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

TEST_CASE("stage output widget exposes a controllable countdown timer") {
    ensure_qapplication();
    shekinah::ui::StageOutputWidget widget;
    widget.set_timer(shekinah::domain::StageTimer{300, 60, false});

    REQUIRE(widget.findChild<QLabel*>(QStringLiteral("stage-timer-display"))->text() == "04:00");
    REQUIRE(widget.findChild<QSpinBox*>(QStringLiteral("stage-timer-duration"))->value() == 5);
    auto* start_pause = widget.findChild<QPushButton*>(QStringLiteral("stage-timer-start-pause"));
    auto* reset = widget.findChild<QPushButton*>(QStringLiteral("stage-timer-reset"));
    REQUIRE(start_pause != nullptr);
    REQUIRE(reset != nullptr);

    shekinah::domain::StageTimer changed;
    widget.set_timer_change_handler([&](shekinah::domain::StageTimer timer) { changed = timer; });
    start_pause->click();
    REQUIRE(changed.running);
    REQUIRE(start_pause->text() == "Pause");
    reset->click();
    REQUIRE(changed.elapsed_seconds == 0);
    REQUIRE_FALSE(changed.running);
}
