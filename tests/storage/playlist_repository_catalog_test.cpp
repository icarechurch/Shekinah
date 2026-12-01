#include <catch2/catch_test_macros.hpp>

#include "internal/sqlite_playlist_repository.hpp"
#include "test_project.hpp"
#include "shekinah/storage/project_store.hpp"

using namespace shekinah::domain;
using namespace shekinah::storage;

TEST_CASE("SQLite playlist repository lists and initializes the default playlist") {
    auto project = TestProject::create();
    auto store = ProjectStore::create_or_open(project.root() / "Sunday");
    REQUIRE(store);

    SqlitePlaylistRepository repository{*store};

    REQUIRE(repository.ensure_playlist(PlaylistId{"default-service"}, "Service Order"));
    const auto first_list = repository.list_playlists();
    REQUIRE(first_list);
    REQUIRE(first_list->size() == 1);
    REQUIRE(first_list->front() == Playlist{PlaylistId{"default-service"}, "Service Order"});

    REQUIRE(repository.ensure_playlist(PlaylistId{"default-service"}, "Sunday Morning"));
    const auto second_list = repository.list_playlists();
    REQUIRE(second_list);
    REQUIRE(second_list->size() == 1);
    REQUIRE(second_list->front() == Playlist{PlaylistId{"default-service"}, "Sunday Morning"});
}
