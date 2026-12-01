#include <catch2/catch_test_macros.hpp>

#include "playlist_refresh_coordinator.hpp"
#include "playlist_coordinator.hpp"
#include "service_order_view_coordinator.hpp"
#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"
#include "test_project.hpp"

namespace {

shekinah::domain::Song make_song() {
    return shekinah::domain::Song{
        shekinah::domain::SongId{"song-a"},
        "Goodness",
        std::nullopt,
        {shekinah::domain::Slide{
            shekinah::domain::CueId{"cue-a"}, "Verse", {"You are good"}, std::nullopt}}};
}

struct PlaylistRefreshFixture {
    PlaylistRefreshFixture()
        : project(TestProject::create()),
          session(),
          presentation(),
          playlists(session),
          views(session, presentation),
          refresh(session, presentation, playlists, views) {
        REQUIRE(session.open(project.root() / "Sunday"));
        REQUIRE(session.save_song(make_song()));
        REQUIRE(playlists.ensure_default_playlist());
    }

    TestProject project;
    shekinah::storage::ProjectSession session;
    shekinah::application::PresentationService presentation;
    shekinah::ui::PlaylistCoordinator playlists;
    shekinah::ui::ServiceOrderViewCoordinator views;
    shekinah::ui::PlaylistRefreshCoordinator refresh;
};

}  // namespace

TEST_CASE("project-open playlist refresh resets presentation and selects first item") {
    PlaylistRefreshFixture fixture;
    const auto item = fixture.playlists.append(shekinah::domain::ContentRef::song("song-a"));
    REQUIRE(item);
    fixture.presentation.register_song(make_song());
    REQUIRE(fixture.presentation.set_service_order({*item}));
    REQUIRE(fixture.presentation.take_live(item->id, shekinah::domain::CueId{"cue-a"}));

    const auto projection = fixture.refresh.refresh(shekinah::ui::PlaylistRefreshMode::project_open);

    REQUIRE(projection.playlists.size() == 1);
    REQUIRE(projection.active_playlist == shekinah::domain::PlaylistId{"default-service"});
    REQUIRE(projection.views.size() == 1);
    REQUIRE(projection.views.front().label == QStringLiteral("Goodness"));
    REQUIRE(projection.select_first);
    REQUIRE(fixture.presentation.program().mode == shekinah::domain::ProgramMode::clear);
    REQUIRE_FALSE(fixture.presentation.program().live_cue.has_value());
}

TEST_CASE("preserving playlist refresh keeps the live Program state") {
    PlaylistRefreshFixture fixture;
    const auto item = fixture.playlists.append(shekinah::domain::ContentRef::song("song-a"));
    REQUIRE(item);
    fixture.presentation.register_song(make_song());
    REQUIRE(fixture.presentation.set_service_order({*item}));
    REQUIRE(fixture.presentation.take_live(item->id, shekinah::domain::CueId{"cue-a"}));
    const auto before = fixture.presentation.program();

    const auto projection =
        fixture.refresh.refresh(shekinah::ui::PlaylistRefreshMode::preserve_program);

    REQUIRE(projection.views.size() == 1);
    REQUIRE_FALSE(projection.select_first);
    REQUIRE(fixture.presentation.program() == before);
}
