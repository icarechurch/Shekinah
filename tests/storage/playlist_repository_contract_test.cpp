#include <catch2/catch_test_macros.hpp>

#include "shekinah/storage/playlist_repository.hpp"

using namespace shekinah::domain;
using namespace shekinah::storage;

namespace {

class FakePlaylistRepository final : public PlaylistRepository {
public:
    Result<std::vector<Playlist>> list_playlists() const override {
        return Result<std::vector<Playlist>>::ok(playlists);
    }

    Status ensure_playlist(const PlaylistId&, std::string) override { return success(); }

    Result<Playlist> create_playlist(const PlaylistId& id, std::string title) override {
        return Result<Playlist>::ok(Playlist{id, std::move(title)});
    }

    Status rename_playlist(const PlaylistId&, std::string) override { return success(); }
    Status delete_playlist(const PlaylistId&) override { return success(); }

    Result<PlaylistItem> append_to_playlist(
        const PlaylistId&, ContentRef content) override {
        return Result<PlaylistItem>::ok(
            PlaylistItem{PlaylistItemId{"item-1"}, std::move(content), 0});
    }

    Status remove_from_playlist(const PlaylistItemId&) override { return success(); }
    Status move_in_playlist(const PlaylistItemId&, std::int64_t) override { return success(); }

    Result<std::vector<PlaylistItem>> load_playlist(const PlaylistId&) const override {
        return Result<std::vector<PlaylistItem>>::ok({});
    }

    std::vector<Playlist> playlists{
        Playlist{PlaylistId{"sunday"}, "Sunday"},
    };
};

}  // namespace

TEST_CASE("playlist repository contract exposes playlist catalog methods") {
    FakePlaylistRepository repository;

    const auto listed = repository.list_playlists();

    REQUIRE(listed);
    REQUIRE(listed->size() == 1);
    REQUIRE(listed->front().title == "Sunday");
}
