#include <catch2/catch_test_macros.hpp>

#include <QColor>
#include <QImage>

#include "shekinah/media/image_cache.hpp"
#include "shekinah/media/decoded_image_cache.hpp"

using namespace shekinah::domain;
using namespace shekinah::media;

TEST_CASE("image cache evicts least recently used entries above its byte cap") {
    ImageCache cache{1024};
    cache.put(AssetId{"a"}, ImageBytes{700});
    cache.put(AssetId{"b"}, ImageBytes{700});

    REQUIRE(cache.resident_bytes() <= 1024);
    REQUIRE_FALSE(cache.contains(AssetId{"a"}));
    REQUIRE(cache.contains(AssetId{"b"}));
}

TEST_CASE("image cache rejects an entry larger than its complete budget") {
    ImageCache cache{1024};
    cache.put(AssetId{"large"}, ImageBytes{2048});

    REQUIRE(cache.resident_bytes() == 0);
    REQUIRE_FALSE(cache.contains(AssetId{"large"}));
}

TEST_CASE("decoded image cache shares immutable images and evicts by byte budget") {
    DecodedImageCache cache{2048};
    QImage first{16, 16, QImage::Format_RGB32};
    first.fill(Qt::red);
    QImage second{16, 16, QImage::Format_RGB32};
    second.fill(Qt::green);
    QImage third{16, 16, QImage::Format_RGB32};
    third.fill(Qt::blue);

    cache.put("first", first);
    cache.put("second", second);
    const auto retained = cache.find("first");
    cache.put("third", third);

    REQUIRE(retained != nullptr);
    REQUIRE(retained->pixelColor(0, 0) == QColor{Qt::red});
    REQUIRE(cache.find("first") != nullptr);
    REQUIRE(cache.find("second") == nullptr);
    REQUIRE(cache.resident_bytes() <= 2048);
}

TEST_CASE("decoded image cache clear does not invalidate output-held image handles") {
    DecodedImageCache cache{2048};
    QImage image{8, 8, QImage::Format_RGB32};
    image.fill(Qt::yellow);
    cache.put("yellow", image);
    const auto retained = cache.find("yellow");

    cache.clear();

    REQUIRE(cache.entry_count() == 0);
    REQUIRE(retained != nullptr);
    REQUIRE(retained->pixelColor(0, 0) == QColor{Qt::yellow});
}

TEST_CASE("decoded image cache can shed entries when the performance budget changes") {
    DecodedImageCache cache{2048};
    QImage image{16, 16, QImage::Format_RGB32};
    image.fill(Qt::cyan);
    cache.put("cyan", image);
    REQUIRE(cache.resident_bytes() > 0);

    cache.set_byte_cap(1);

    REQUIRE(cache.resident_bytes() == 0);
    REQUIRE(cache.find("cyan") == nullptr);
}
