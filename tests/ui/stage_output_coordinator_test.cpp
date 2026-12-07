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
