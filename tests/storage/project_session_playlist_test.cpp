#include <catch2/catch_test_macros.hpp>

#include "test_project.hpp"
#include "shekinah/storage/project_session.hpp"

using namespace shekinah::domain;
using namespace shekinah::storage;

TEST_CASE("project session playlist methods reject a closed session") {
    ProjectSession session;

    const auto listed = session.list_playlists();
    REQUIRE_FALSE(listed);
    REQUIRE(listed.error().code == ErrorCode::storage_failure);
    REQUIRE_FALSE(session.ensure_playlist(PlaylistId{"sunday"}, "Sunday"));
    REQUIRE_FALSE(session.create_playlist(PlaylistId{"sunday"}, "Sunday"));
    REQUIRE_FALSE(session.rename_playlist(PlaylistId{"sunday"}, "Sunday"));
    REQUIRE_FALSE(session.delete_playlist(PlaylistId{"sunday"}));
    REQUIRE_FALSE(session.append_to_playlist(PlaylistId{"sunday"}, ContentRef::song("song-a")));
    REQUIRE_FALSE(session.remove_playlist_item(PlaylistItemId{"item-1"}));
    REQUIRE_FALSE(session.move_playlist_item(PlaylistItemId{"item-1"}, 0));
    REQUIRE_FALSE(session.load_playlist(PlaylistId{"sunday"}));
}

TEST_CASE("project session exposes playlist catalog and blank item loading") {
    auto project = TestProject::create();
    ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    REQUIRE(session.ensure_playlist(PlaylistId{"default-service"}, "Service Order"));
    const auto created = session.create_playlist(PlaylistId{"sunday"}, "Sunday Morning");
    REQUIRE(created);
    REQUIRE(created->id == PlaylistId{"sunday"});
    REQUIRE(created->title == "Sunday Morning");

    const auto listed = session.list_playlists();
    REQUIRE(listed);
    REQUIRE(listed->size() == 2);
    const auto items = session.load_playlist(PlaylistId{"sunday"});
    REQUIRE(items);
    REQUIRE(items->empty());
}

TEST_CASE("legacy service-order session methods share the playlist repository rows") {
    auto project = TestProject::create();
    ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    const Song song{
        SongId{"song-a"},
        "Goodness",
        std::nullopt,
        {Slide{CueId{"cue-a"}, "Verse", {"You are good"}, std::nullopt}},
    };
    REQUIRE(session.save_song(song));
    REQUIRE(session.create_playlist(PlaylistId{"sunday"}, "Sunday"));

    const auto item = session.append_to_service_order(
        ServiceOrderId{"sunday"}, ContentRef::song("song-a"));
    REQUIRE(item);
    auto playlist_items = session.load_playlist(PlaylistId{"sunday"});
    REQUIRE(playlist_items);
    REQUIRE(playlist_items->size() == 1);
    REQUIRE(playlist_items->front().id == item->id);

    REQUIRE(session.move_service_order_item(item->id, 0));
    REQUIRE(session.remove_service_order_item(item->id));
    playlist_items = session.load_playlist(PlaylistId{"sunday"});
    REQUIRE(playlist_items);
    REQUIRE(playlist_items->empty());
}
