#include <catch2/catch_test_macros.hpp>

#include "shekinah/application/playlist_name_policy.hpp"

using namespace shekinah::application;
using namespace shekinah::domain;

TEST_CASE("playlist title normalization trims surrounding whitespace") {
    const auto normalized = normalize_playlist_title("  Sunday  ");

    REQUIRE(normalized);
    REQUIRE(normalized.value() == "Sunday");
}

TEST_CASE("playlist title normalization rejects blank input") {
    const auto normalized = normalize_playlist_title(" \t\n ");

    REQUIRE_FALSE(normalized);
    REQUIRE(normalized.error().code == ErrorCode::invalid_input);
}

TEST_CASE("playlist title availability is case insensitive") {
    const std::vector<Playlist> playlists{
        Playlist{PlaylistId{"sunday"}, "Sunday"},
        Playlist{PlaylistId{"evening"}, "Evening"},
    };

    const auto available = playlist_title_available(playlists, "sUnDaY", std::nullopt);

    REQUIRE_FALSE(available);
    REQUIRE(available.error().code == ErrorCode::invalid_input);
}

TEST_CASE("playlist title availability excludes the playlist being renamed") {
    const std::vector<Playlist> playlists{
        Playlist{PlaylistId{"sunday"}, "Sunday"},
        Playlist{PlaylistId{"evening"}, "Evening"},
    };

    REQUIRE(playlist_title_available(playlists, "sUnDaY", PlaylistId{"sunday"}));
}
