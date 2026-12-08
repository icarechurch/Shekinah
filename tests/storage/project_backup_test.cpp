#include <catch2/catch_test_macros.hpp>

#include "shekinah/storage/project_backup.hpp"
#include "test_project.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace {

void write_manifest(const std::filesystem::path& bundle, nlohmann::json files) {
    std::ofstream output{bundle / "manifest.json"};
    output << nlohmann::json{
                    {"format", "shekinah-project-backup"},
                    {"format_version", shekinah::domain::kProjectBackupFormatVersion},
                    {"project_title", "Sunday"},
                    {"files", std::move(files)}}
                    .dump(2);
}

}  // namespace

TEST_CASE("project backup inspection inventories the database and assets") {
    auto project = TestProject::create();
    std::filesystem::create_directories(project.root() / "Sunday" / "assets");
    std::ofstream{project.root() / "Sunday" / "shekinah.sqlite"} << "db";
    std::ofstream{project.root() / "Sunday" / "assets" / "welcome.png"} << "asset";

    shekinah::storage::ProjectBackupService service;
    const auto inspected = service.inspect_project(project.root() / "Sunday");
    REQUIRE(inspected);
    REQUIRE(inspected->project_title == "Sunday");
    REQUIRE(inspected->files.size() == 2);
    REQUIRE(inspected->files[0].relative_path == "shekinah.sqlite");
    REQUIRE(inspected->files[1].relative_path == "assets/welcome.png");
    REQUIRE(inspected->files[1].size_bytes == 5);
}

TEST_CASE("project backup inspection rejects traversal and missing files") {
    auto project = TestProject::create();
    const auto bundle = project.root() / "bundle";
    std::filesystem::create_directories(bundle);
    std::ofstream{bundle / "shekinah.sqlite"} << "db";
    write_manifest(bundle, {{{"path", "../outside"}, {"size_bytes", 0}}});

    shekinah::storage::ProjectBackupService service;
    REQUIRE_FALSE(service.inspect_bundle(bundle));

    write_manifest(bundle, {{{"path", "shekinah.sqlite"}, {"size_bytes", 99}}});
    REQUIRE_FALSE(service.inspect_bundle(bundle));
}
