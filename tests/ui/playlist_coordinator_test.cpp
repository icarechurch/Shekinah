#include <catch2/catch_test_macros.hpp>

#include "playlist_coordinator.hpp"
#include "shekinah/storage/project_session.hpp"
#include "test_project.hpp"

TEST_CASE("playlist coordinator tracks a validated active playlist") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    shekinah::ui::PlaylistCoordinator coordinator{session};
    REQUIRE(coordinator.ensure_default_playlist());
    REQUIRE(coordinator.active() == shekinah::domain::PlaylistId{"default-service"});

    const auto second = session.create_playlist(
        shekinah::domain::PlaylistId{"playlist-1"}, "Evening Service");
    REQUIRE(second);
    REQUIRE(coordinator.activate(second->id));
    REQUIRE(coordinator.active() == second->id);

    const auto before_rejected_activation = coordinator.active();
    REQUIRE_FALSE(coordinator.activate(shekinah::domain::PlaylistId{"missing-playlist"}));
    REQUIRE(coordinator.active() == before_rejected_activation);
}
