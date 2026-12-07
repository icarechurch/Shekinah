#include <catch2/catch_test_macros.hpp>

#include <QApplication>

#include "shekinah/ui/stage_output_window.hpp"

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_stage_window_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("stage output window owns a reusable confidence surface") {
    ensure_qapplication();
    shekinah::ui::StageOutputWindow window;
    REQUIRE(window.objectName() == QStringLiteral("stage-output-window"));
    REQUIRE(window.stage_widget() ==
            static_cast<shekinah::ui::StageOutputWidget*>(window.centralWidget()));
    REQUIRE(window.windowTitle() == QStringLiteral("Shekinah Stage / Confidence"));
}
