#include <catch2/catch_test_macros.hpp>

#include "shekinah/domain/model.hpp"

using namespace shekinah::domain;

TEST_CASE("playlist metadata preserves its id and title") {
    const Playlist playlist{PlaylistId{"sunday"}, "Sunday Service"};

    REQUIRE(playlist.id == PlaylistId{"sunday"});
    REQUIRE(playlist.title == "Sunday Service");
    REQUIRE(playlist == Playlist{PlaylistId{"sunday"}, "Sunday Service"});
}

TEST_CASE("service-order names remain source-compatible playlist aliases") {
    const ServiceOrderId order_id{"legacy-order"};
    const ServiceOrderItem item{
        ServiceOrderItemId{"item-1"}, ContentRef::song("song-a"), 0};

    REQUIRE(order_id == PlaylistId{"legacy-order"});
    REQUIRE(item.id == PlaylistItemId{"item-1"});
    REQUIRE(item.content == ContentRef::song("song-a"));
}
