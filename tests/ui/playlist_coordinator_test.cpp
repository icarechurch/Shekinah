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

TEST_CASE("playlist coordinator creates deterministic blank playlists") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    shekinah::ui::PlaylistCoordinator coordinator{session};
    REQUIRE(coordinator.ensure_default_playlist());

    const auto first = coordinator.create("  Morning Service  ");
    REQUIRE(first);
    REQUIRE(*first == shekinah::domain::PlaylistId{"playlist-1"});
    REQUIRE(coordinator.active() == *first);
    REQUIRE(coordinator.load_active());
    REQUIRE(coordinator.load_active()->empty());

    const auto second = coordinator.create("Evening Service");
    REQUIRE(second);
    REQUIRE(*second == shekinah::domain::PlaylistId{"playlist-2"});
    REQUIRE(coordinator.active() == *second);
    REQUIRE(coordinator.load_active()->empty());

    const auto playlists = coordinator.list();
    REQUIRE(playlists);
    REQUIRE(playlists->size() == 3);
    REQUIRE((*playlists)[1].title == "Morning Service");
    REQUIRE((*playlists)[2].title == "Evening Service");
}

TEST_CASE("playlist coordinator validates and renames playlists") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    shekinah::ui::PlaylistCoordinator coordinator{session};
    REQUIRE(coordinator.ensure_default_playlist());
    const auto second = coordinator.create("Evening Service");
    REQUIRE(second);

    REQUIRE(coordinator.validate_new_title("  Morning Service  "));
    REQUIRE_FALSE(coordinator.validate_new_title("   "));
    REQUIRE_FALSE(coordinator.validate_new_title("service ORDER"));
    REQUIRE(coordinator.validate_rename_title(
        shekinah::domain::PlaylistId{"default-service"}, "Service Order"));

    REQUIRE(coordinator.rename(*second, "  Morning Service  "));
    REQUIRE(coordinator.active() == *second);
    const auto renamed = coordinator.list();
    REQUIRE(renamed);
    REQUIRE((*renamed)[1].title == "Morning Service");

    REQUIRE_FALSE(coordinator.rename(*second, "Service Order"));
    REQUIRE_FALSE(coordinator.rename(*second, "   "));
    REQUIRE(coordinator.rename(*second, "Morning Service"));
    REQUIRE(coordinator.active() == *second);
}

TEST_CASE("playlist coordinator guards deletion and chooses a safe fallback") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    shekinah::ui::PlaylistCoordinator coordinator{session};
    REQUIRE(coordinator.ensure_default_playlist());
    const auto first = coordinator.create("First Service");
    const auto second = coordinator.create("Second Service");
    const auto third = coordinator.create("Third Service");
    REQUIRE(first);
    REQUIRE(second);
    REQUIRE(third);

    REQUIRE(coordinator.activate(*first));
    const auto middle_fallback = coordinator.delete_playlist(*first);
    REQUIRE(middle_fallback);
    REQUIRE(*middle_fallback == shekinah::domain::PlaylistId{"default-service"});
    REQUIRE(coordinator.active() == *middle_fallback);

    REQUIRE(coordinator.activate(shekinah::domain::PlaylistId{"default-service"}));
    const auto first_fallback = coordinator.delete_playlist(
        shekinah::domain::PlaylistId{"default-service"});
    REQUIRE(first_fallback);
    REQUIRE(*first_fallback == *second);
    REQUIRE(coordinator.active() == *first_fallback);

    REQUIRE(coordinator.activate(*second));
    const auto non_active_fallback = coordinator.delete_playlist(*third);
    REQUIRE(non_active_fallback);
    REQUIRE(*non_active_fallback == *second);
    REQUIRE(coordinator.active() == *second);

    const auto final_delete = coordinator.delete_playlist(*second);
    REQUIRE_FALSE(final_delete);
    REQUIRE(coordinator.active() == *second);
}
