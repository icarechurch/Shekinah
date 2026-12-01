#include <catch2/catch_test_macros.hpp>

#include "internal/sqlite_playlist_repository.hpp"
#include "test_project.hpp"
#include "shekinah/storage/content_repository.hpp"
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

TEST_CASE("SQLite playlist repository validates creation and rename titles") {
    auto project = TestProject::create();
    auto store = ProjectStore::create_or_open(project.root() / "Sunday");
    REQUIRE(store);

    SqlitePlaylistRepository repository{*store};

    REQUIRE(repository.create_playlist(PlaylistId{"morning"}, "Morning"));
    REQUIRE_FALSE(repository.create_playlist(PlaylistId{"morning"}, "Another Morning"));
    REQUIRE_FALSE(repository.create_playlist(PlaylistId{"blank"}, ""));
    REQUIRE_FALSE(repository.create_playlist(PlaylistId{"duplicate-title"}, "mOrNiNg"));
    REQUIRE(repository.rename_playlist(PlaylistId{"morning"}, "mOrNiNg"));
}

TEST_CASE("SQLite playlist deletion cascades items without deleting reusable content") {
    auto project = TestProject::create();
    auto store = ProjectStore::create_or_open(project.root() / "Sunday");
    REQUIRE(store);

    SqliteContentRepository content{*store};
    SqlitePlaylistRepository repository{*store};
    const Song song{
        SongId{"song-a"},
        "Goodness",
        std::nullopt,
        {Slide{CueId{"cue-a"}, "Verse", {"You are good"}, std::nullopt}},
    };
    REQUIRE(content.save_song(song));
    REQUIRE(repository.create_playlist(PlaylistId{"sunday"}, "Sunday"));
    const auto item = repository.append_to_playlist(PlaylistId{"sunday"}, ContentRef::song("song-a"));
    REQUIRE(item);

    REQUIRE(repository.delete_playlist(PlaylistId{"sunday"}));
    const auto items = repository.load_playlist(PlaylistId{"sunday"});
    REQUIRE(items);
    REQUIRE(items->empty());
    REQUIRE(content.load_song(SongId{"song-a"}));
    const auto unknown = repository.delete_playlist(PlaylistId{"missing"});
    REQUIRE_FALSE(unknown);
    REQUIRE(unknown.error().code == ErrorCode::not_found);
}
