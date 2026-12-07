#include <catch2/catch_test_macros.hpp>

#include <fstream>

#include "internal/sqlite_playlist_repository.hpp"
#include "test_project.hpp"
#include "shekinah/storage/asset_importer.hpp"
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
    REQUIRE_FALSE(items);
    REQUIRE(items.error().code == ErrorCode::not_found);
    sqlite3_stmt* count_statement = nullptr;
    REQUIRE(sqlite3_prepare_v2(
                store->native_handle(),
                "SELECT COUNT(*) FROM service_order_items WHERE service_order_id='sunday';",
                -1,
                &count_statement,
                nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_step(count_statement) == SQLITE_ROW);
    REQUIRE(sqlite3_column_int64(count_statement, 0) == 0);
    sqlite3_finalize(count_statement);
    REQUIRE(content.load_song(SongId{"song-a"}));
    const auto unknown = repository.delete_playlist(PlaylistId{"missing"});
    REQUIRE_FALSE(unknown);
    REQUIRE(unknown.error().code == ErrorCode::not_found);
}

TEST_CASE("SQLite playlist item operations preserve order and reject unknown playlists") {
    auto project = TestProject::create();
    auto store = ProjectStore::create_or_open(project.root() / "Sunday");
    REQUIRE(store);

    SqliteContentRepository content{*store};
    SqlitePlaylistRepository repository{*store};
    for (const auto& song_id : {"song-a", "song-b", "song-c"}) {
        REQUIRE(content.save_song(Song{
            SongId{song_id},
            song_id,
            std::nullopt,
            {Slide{CueId{std::string{song_id} + "-cue"}, "Verse", {"Line"}, std::nullopt}},
        }));
    }
    REQUIRE(repository.create_playlist(PlaylistId{"sunday"}, "Sunday"));

    const auto first = repository.append_to_playlist(PlaylistId{"sunday"}, ContentRef::song("song-a"));
    const auto second = repository.append_to_playlist(PlaylistId{"sunday"}, ContentRef::song("song-b"));
    const auto third = repository.append_to_playlist(PlaylistId{"sunday"}, ContentRef::song("song-c"));
    REQUIRE(first);
    REQUIRE(second);
    REQUIRE(third);

    REQUIRE(repository.move_in_playlist(third->id, 0));
    const auto moved = repository.load_playlist(PlaylistId{"sunday"});
    REQUIRE(moved);
    REQUIRE(moved->size() == 3);
    REQUIRE(moved->at(0).content == ContentRef::song("song-c"));
    REQUIRE(moved->at(0).ordinal == 0);
    REQUIRE(moved->at(1).content == ContentRef::song("song-a"));
    REQUIRE(moved->at(1).ordinal == 1);
    REQUIRE(moved->at(2).content == ContentRef::song("song-b"));
    REQUIRE(moved->at(2).ordinal == 2);

    REQUIRE(repository.remove_from_playlist(moved->at(1).id));
    const auto after_remove = repository.load_playlist(PlaylistId{"sunday"});
    REQUIRE(after_remove);
    REQUIRE(after_remove->size() == 2);
    REQUIRE(after_remove->at(0).content == ContentRef::song("song-c"));
    REQUIRE(after_remove->at(1).content == ContentRef::song("song-b"));
    REQUIRE_FALSE(repository.append_to_playlist(
        PlaylistId{"sunday"}, ContentRef::song("missing")));

    const auto unknown = repository.load_playlist(PlaylistId{"missing"});
    REQUIRE_FALSE(unknown);
    REQUIRE(unknown.error().code == ErrorCode::not_found);
}

TEST_CASE("SQLite playlist repository stores reusable media cues") {
    auto project = TestProject::create();
    auto store = ProjectStore::create_or_open(project.root() / "Sunday");
    REQUIRE(store);

    SqliteContentRepository content{*store};
    SqlitePlaylistRepository repository{*store};
    const auto source = project.root() / "announcement.png";
    std::ofstream{source, std::ios::binary} << "image fixture";
    const auto asset = AssetImporter{*store}.import_file(source);
    REQUIRE(asset);
    REQUIRE(content.save_media(MediaCue{MediaId{"media-a"}, "Welcome", asset->id}));
    REQUIRE(repository.create_playlist(PlaylistId{"sunday"}, "Sunday"));

    const auto item = repository.append_to_playlist(
        PlaylistId{"sunday"}, ContentRef::media("media-a"));
    REQUIRE(item);

    const auto loaded = repository.load_playlist(PlaylistId{"sunday"});
    REQUIRE(loaded);
    REQUIRE(loaded->size() == 1);
    REQUIRE(loaded->front().content == ContentRef::media("media-a"));
}
