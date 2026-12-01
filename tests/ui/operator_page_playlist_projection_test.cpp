#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QLabel>

#include "operator_page_projection_coordinator.hpp"
#include "playlist_refresh_coordinator.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/service_order_widget.hpp"

#include <utility>

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_operator_page_playlist_projection_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

shekinah::ui::ServiceOrderView make_view(const char* id, const char* label) {
    return {
        {shekinah::domain::ServiceOrderItemId{id},
         shekinah::domain::ContentRef::song(id),
         0},
        QString::fromUtf8(label),
        2,
        false,
        false,
    };
}

}  // namespace

TEST_CASE("operator page projection applies playlist catalog and active selection") {
    ensure_qapplication();
    shekinah::ui::OperatorPage page;
    shekinah::ui::OperatorPageProjectionCoordinator projections{page};

    shekinah::ui::PlaylistRefreshProjection projection;
    projection.playlists = {
        {shekinah::domain::PlaylistId{"playlist-morning"}, "Morning Service"},
        {shekinah::domain::PlaylistId{"playlist-evening"}, "Evening Service"},
    };
    projection.active_playlist = shekinah::domain::PlaylistId{"playlist-evening"};
    projection.views = {make_view("item-a", "Welcome"), make_view("item-b", "Worship")};
    projection.select_first = true;

    projections.apply_playlist(std::move(projection));

    REQUIRE(page.service_order_widget()->playlists().size() == 2);
    REQUIRE(page.service_order_widget()->playlists()[0].title == QStringLiteral("Morning Service"));
    REQUIRE(page.service_order_widget()->active_playlist() ==
            shekinah::domain::PlaylistId{"playlist-evening"});
    REQUIRE(page.service_order_widget()->count() == 2);
    REQUIRE(page.service_order_widget()->items()[1].label == QStringLiteral("Worship"));

    page.set_active_presentation_title(QStringLiteral("Worship"));
    page.cue_grid()->set_cues({shekinah::ui::CueView{
        shekinah::domain::CueId{"cue-a"}, QStringLiteral("Verse"), QStringLiteral("Line"), 1}});

    shekinah::ui::PlaylistRefreshProjection empty_projection;
    projections.apply_playlist(std::move(empty_projection));

    REQUIRE(page.service_order_widget()->playlists().empty());
    REQUIRE_FALSE(page.service_order_widget()->active_playlist().has_value());
    REQUIRE(page.service_order_widget()->items().empty());
    REQUIRE(page.cue_grid()->visual_rect(shekinah::domain::CueId{"cue-a"}).isNull());
    const auto* active_item = page.findChild<QLabel*>(QStringLiteral("presentation-active-item"));
    REQUIRE(active_item != nullptr);
    REQUIRE(active_item->text().isEmpty());
    REQUIRE_FALSE(active_item->isVisible());
}
