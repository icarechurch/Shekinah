#include <catch2/catch_test_macros.hpp>

#include "shekinah/domain/model.hpp"

TEST_CASE("project backup manifest describes a portable project snapshot") {
    const shekinah::domain::ProjectBackupManifest manifest{
        shekinah::domain::kProjectBackupFormatVersion,
        "Sunday Service",
        {{"shekinah.sqlite", 4096}, {"assets/welcome.png", 128}}};

    REQUIRE(manifest.format_version == 1);
    REQUIRE(manifest.project_title == "Sunday Service");
    REQUIRE(manifest.files.size() == 2);
    REQUIRE(manifest.files.front().relative_path == "shekinah.sqlite");
    REQUIRE(manifest.files.back().size_bytes == 128);
    REQUIRE(manifest == manifest);
}

TEST_CASE("project backup file equality includes its relative path and size") {
    const shekinah::domain::ProjectBackupFile original{"assets/logo.png", 12};
    REQUIRE(original == shekinah::domain::ProjectBackupFile{"assets/logo.png", 12});
    REQUIRE_FALSE(original == shekinah::domain::ProjectBackupFile{"assets/logo.png", 13});
    REQUIRE_FALSE(original == shekinah::domain::ProjectBackupFile{"assets/other.png", 12});
}
