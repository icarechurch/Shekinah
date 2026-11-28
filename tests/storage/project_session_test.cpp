#include <catch2/catch_test_macros.hpp>

#include "test_project.hpp"
#include "shekinah/storage/project_session.hpp"
#include "shekinah/storage/song_repository.hpp"

#include <fstream>

using namespace shekinah::storage;

TEST_CASE("project session opens a project and exposes typed feature boundaries") {
    auto project = TestProject::create();
    ProjectSession session;

    REQUIRE_FALSE(session.is_open());
    REQUIRE(session.open(project.root() / "Sunday"));
    REQUIRE(session.is_open());
    REQUIRE(session.root() == project.root() / "Sunday");
    REQUIRE(session.songs() != nullptr);
    REQUIRE(session.sermons() != nullptr);
    REQUIRE(session.assets() != nullptr);
    REQUIRE(session.service_orders() != nullptr);
    REQUIRE(session.content_archive() != nullptr);

    const auto source = project.root() / "background.png";
    std::ofstream{source, std::ios::binary} << "image-bytes";
    const auto imported_asset = session.import_asset_file(source);
    REQUIRE(imported_asset);
    REQUIRE(session.list_assets());
    REQUIRE(session.load_asset(imported_asset->id));
    REQUIRE(session.resolve_asset_path(imported_asset->id));

    const auto imported_sermon = session.import_sermon_files(
        shekinah::domain::SermonId{"session-sermon"}, "Session Sermon", {source});
    REQUIRE(imported_sermon);
    REQUIRE(session.load_sermon(imported_sermon->id));

    const shekinah::domain::Song song{
        shekinah::domain::SongId{"session-song"},
        "Session Song",
        std::nullopt,
        {shekinah::domain::Slide{
            shekinah::domain::CueId{"session-cue"}, "Verse", {"Lyrics"}, std::nullopt}},
    };
    REQUIRE(session.save_song(song));
    REQUIRE(session.load_song(song.id));
    REQUIRE(session.list_songs());
    REQUIRE(session.load_song_reflow(song.id));

    const shekinah::domain::ServiceOrderId order_id{"session-order"};
    REQUIRE(session.ensure_service_order(order_id, "Session Order"));
    const auto appended = session.append_to_service_order(
        order_id, shekinah::domain::ContentRef::song(song.id.value));
    REQUIRE(appended);
    REQUIRE(session.load_service_order(order_id));
    REQUIRE(session.move_service_order_item(appended->id, 0));
    REQUIRE(session.remove_service_order_item(appended->id));
}

TEST_CASE("project session close releases the project boundary") {
    auto project = TestProject::create();
    ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    session.close();

    REQUIRE_FALSE(session.is_open());
    REQUIRE(session.root().empty());
    REQUIRE(session.songs() == nullptr);
    REQUIRE(session.sermons() == nullptr);
    REQUIRE(session.assets() == nullptr);
    REQUIRE(session.service_orders() == nullptr);
    REQUIRE(session.content_archive() == nullptr);
}

TEST_CASE("failed project open leaves the session closed") {
    auto project = TestProject::create();
    ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    const auto invalid_root = project.root() / "not-a-directory";
    std::ofstream{invalid_root} << "not a directory";

    REQUIRE_FALSE(session.open(invalid_root));
    REQUIRE_FALSE(session.is_open());
    REQUIRE(session.root().empty());
    REQUIRE(session.songs() == nullptr);
    REQUIRE(session.sermons() == nullptr);
    REQUIRE(session.assets() == nullptr);
    REQUIRE(session.service_orders() == nullptr);
    REQUIRE(session.content_archive() == nullptr);
}
