#include <catch2/catch_test_macros.hpp>

#include <QApplication>

#include "stage_output_coordinator.hpp"
#include "shekinah/ui/stage_output_window.hpp"

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_stage_coordinator_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("stage output coordinator owns one synchronized window") {
    ensure_qapplication();
    shekinah::ui::StageOutputCoordinator coordinator;
    REQUIRE(coordinator.current() == nullptr);

    shekinah::application::StageOutputSnapshot snapshot;
    snapshot.item_title = "Goodness";
    coordinator.set_snapshot(snapshot);
    coordinator.set_notes(QStringLiteral("Watch the bridge"));

    REQUIRE(coordinator.current() != nullptr);
    REQUIRE(coordinator.current()->stage_widget()->snapshot().item_title == "Goodness");
    REQUIRE(coordinator.current()->stage_widget()->notes() == QStringLiteral("Watch the bridge"));
}

TEST_CASE("stage output coordinator retains a projection before the window opens") {
    ensure_qapplication();
    shekinah::ui::StageOutputCoordinator coordinator;
    shekinah::application::StageOutputSnapshot snapshot;
    snapshot.item_title = "Faithfulness";
    coordinator.present(snapshot);
    REQUIRE(coordinator.current() == nullptr);

    coordinator.show_movable();
    REQUIRE(coordinator.current()->stage_widget()->snapshot().item_title == "Faithfulness");
}

TEST_CASE("stage output coordinator retains notes before the window opens") {
    ensure_qapplication();
    shekinah::ui::StageOutputCoordinator coordinator;
    coordinator.present_notes(QStringLiteral("Pastor cue: invite the response"));

    REQUIRE(coordinator.current() == nullptr);
    coordinator.show_movable();
    REQUIRE(coordinator.current()->stage_widget()->notes() ==
            QStringLiteral("Pastor cue: invite the response"));
}

TEST_CASE("stage output coordinator retains a timer before the window opens") {
    ensure_qapplication();
    shekinah::ui::StageOutputCoordinator coordinator;
    coordinator.present_timer(shekinah::domain::StageTimer{600, 120, false});

    REQUIRE(coordinator.current() == nullptr);
    coordinator.show_movable();
    REQUIRE(coordinator.current()->stage_widget()->timer() ==
            shekinah::domain::StageTimer{600, 120, false});

    shekinah::domain::StageTimer changed;
    coordinator.set_timer_change_handler(
        [&](shekinah::domain::StageTimer timer) { changed = timer; });
    coordinator.current()->stage_widget()->timer_widget()->start_pause();
    REQUIRE(changed.running);
}
