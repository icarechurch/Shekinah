#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QLabel>

#include "operator_page_projection_coordinator.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"
#include "shekinah/ui/service_order_widget.hpp"

#include <utility>

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_operator_page_projection_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("operator page projection applies typed feature projections") {
    ensure_qapplication();
    shekinah::ui::OperatorPage page;
    shekinah::ui::OperatorPageProjectionCoordinator projections{page};

    shekinah::ui::ServiceOrderRefreshProjection service_order;
    service_order.views.push_back({
        {shekinah::domain::ServiceOrderItemId{"item-a"},
         shekinah::domain::ContentRef::song("song-a"),
         0},
        QStringLiteral("Goodness"),
        2,
        true,
        false,
    });
    service_order.select_first = true;
    projections.apply_service_order(std::move(service_order));
    REQUIRE(page.service_order_widget()->count() == 1);
    REQUIRE(page.service_order_widget()->items().front().label == QStringLiteral("Goodness"));

    shekinah::ui::CueRefreshProjection cues;
    cues.views.title = QStringLiteral("Goodness");
    cues.active_presentation_title = QStringLiteral("Goodness");
    cues.views.cues.push_back({
        shekinah::domain::CueId{"cue-a"},
        QStringLiteral("Verse"),
        QStringLiteral("You are good"),
        1,
        {},
        shekinah::domain::FitMode::cover,
        {},
        true,
    });
    projections.apply_cues(std::move(cues));
    REQUIRE(page.cue_grid()->findChild<QWidget*>(QStringLiteral("cue-cue-a")) != nullptr);
    const auto* active_item = page.findChild<QLabel*>(QStringLiteral("presentation-active-item"));
    REQUIRE(active_item != nullptr);
    REQUIRE(active_item->text().contains(QStringLiteral("Goodness")));

    shekinah::ui::ProgramStatusProjection status;
    status.program.mode = shekinah::domain::ProgramMode::black;
    projections.apply_program_status(std::move(status));
    const auto* cue_label = page.program_status()->findChild<QLabel*>(QStringLiteral("program-cue"));
    REQUIRE(cue_label != nullptr);
    REQUIRE(cue_label->text() == QStringLiteral("No cue live"));
}
