#include <catch2/catch_test_macros.hpp>

#include "playlist_coordinator.hpp"
#include "project_feature_services.hpp"
#include "project_lifecycle_coordinator.hpp"
#include "project_operations_services.hpp"
#include "shekinah/application/presentation_service.hpp"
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

TEST_CASE("playlist coordinator scopes item mutations to the active playlist") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));
    REQUIRE(session.save_song({shekinah::domain::SongId{"song-a"}, "First Song", std::nullopt, {}}));
    REQUIRE(session.save_song({shekinah::domain::SongId{"song-b"}, "Second Song", std::nullopt, {}}));

    shekinah::ui::PlaylistCoordinator coordinator{session};
    REQUIRE(coordinator.ensure_default_playlist());
    const auto first = coordinator.create("First Playlist");
    REQUIRE(first);
    REQUIRE(coordinator.activate(shekinah::domain::PlaylistId{"default-service"}));
    const auto second = coordinator.create("Second Playlist");
    REQUIRE(second);

    const auto first_item = coordinator.append(shekinah::domain::ContentRef::song("song-a"));
    const auto second_item = coordinator.append(shekinah::domain::ContentRef::song("song-b"));
    REQUIRE(first_item);
    REQUIRE(second_item);
    REQUIRE(coordinator.move(second_item->id, 0));

    const auto active_items = coordinator.load_active();
    REQUIRE(active_items);
    REQUIRE(active_items->size() == 2);
    REQUIRE((*active_items)[0].id == second_item->id);
    REQUIRE((*active_items)[1].id == first_item->id);

    REQUIRE(coordinator.remove(second_item->id));
    REQUIRE(coordinator.load_active()->size() == 1);
    REQUIRE((*coordinator.load_active())[0].id == first_item->id);

    REQUIRE(coordinator.activate(*first));
    REQUIRE(coordinator.load_active());
    REQUIRE(coordinator.load_active()->empty());
}

TEST_CASE("project feature services compose a playlist coordinator") {
    auto project = TestProject::create();
    shekinah::application::PresentationService presentation;
    shekinah::ui::ProjectFeatureServices features{presentation};

    REQUIRE(features.operations().lifecycle().open(project.root() / "Sunday"));
    auto& playlists = features.operations().playlists();
    REQUIRE(playlists.list());
    REQUIRE(playlists.list()->size() == 1);
    REQUIRE(playlists.activate(shekinah::domain::PlaylistId{"default-service"}));
    REQUIRE(playlists.active() == shekinah::domain::PlaylistId{"default-service"});
}
