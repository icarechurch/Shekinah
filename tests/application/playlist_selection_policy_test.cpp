#include <catch2/catch_test_macros.hpp>

#include "shekinah/application/playlist_selection_policy.hpp"

using namespace shekinah::application;
using namespace shekinah::domain;

namespace {

std::vector<Playlist> playlists() {
    return {
        Playlist{PlaylistId{"morning"}, "Morning"},
        Playlist{PlaylistId{"midday"}, "Midday"},
        Playlist{PlaylistId{"evening"}, "Evening"},
    };
}

}  // namespace

TEST_CASE("deleting the final playlist is rejected") {
    const std::vector<Playlist> only_playlist{
        Playlist{PlaylistId{"sunday"}, "Sunday"},
    };

    const auto fallback = choose_playlist_after_delete(only_playlist, PlaylistId{"sunday"});

    REQUIRE_FALSE(fallback);
    REQUIRE(fallback.error().code == ErrorCode::invalid_input);
}

TEST_CASE("deleting a middle playlist selects its predecessor") {
    const auto fallback = choose_playlist_after_delete(playlists(), PlaylistId{"midday"});

    REQUIRE(fallback);
    REQUIRE(fallback.value() == PlaylistId{"morning"});
}

TEST_CASE("deleting the first playlist selects the first remaining playlist") {
    const auto fallback = choose_playlist_after_delete(playlists(), PlaylistId{"morning"});

    REQUIRE(fallback);
    REQUIRE(fallback.value() == PlaylistId{"midday"});
}

TEST_CASE("deleting an unknown playlist is rejected") {
    const auto fallback = choose_playlist_after_delete(playlists(), PlaylistId{"missing"});

    REQUIRE_FALSE(fallback);
    REQUIRE(fallback.error().code == ErrorCode::not_found);
}
