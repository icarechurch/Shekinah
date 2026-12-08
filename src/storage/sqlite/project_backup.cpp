#include "shekinah/storage/project_backup.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <nlohmann/json.hpp>
#include <utility>

namespace shekinah::storage {
namespace {

constexpr char kManifestFileName[] = "manifest.json";
constexpr char kManifestFormat[] = "shekinah-project-backup";

domain::Result<domain::ProjectBackupManifest> failure(
    domain::ErrorCode code, std::string message) {
    return domain::Result<domain::ProjectBackupManifest>::fail({code, std::move(message)});
}

bool safe_relative_path(const std::filesystem::path& path) {
    if (path.empty() || path.is_absolute()) {
        return false;
    }
    for (const auto& part : path) {
        if (part == ".." || part == ".") {
            return false;
        }
    }
    const auto generic = path.generic_string();
    return generic == "shekinah.sqlite" || generic.starts_with("assets/");
}

bool contains_file(const domain::ProjectBackupManifest& manifest, std::string_view path) {
    return std::any_of(manifest.files.begin(), manifest.files.end(), [&](const auto& file) {
        return file.relative_path == path;
    });
}

domain::Result<domain::ProjectBackupManifest> decode_manifest(
    const std::filesystem::path& manifest_path) {
    std::ifstream input{manifest_path};
    if (!input) {
        return failure(domain::ErrorCode::io_failure, "Could not open backup manifest");
    }

    try {
        const auto json = nlohmann::json::parse(input);
        domain::ProjectBackupManifest manifest;
        manifest.format_version = json.at("format_version").get<int>();
        if (json.at("format").get<std::string>() != kManifestFormat) {
            return failure(domain::ErrorCode::invalid_input, "Backup manifest format is unknown");
        }
        manifest.project_title = json.at("project_title").get<std::string>();
        for (const auto& entry : json.at("files")) {
            domain::ProjectBackupFile file{
                entry.at("path").get<std::string>(), entry.at("size_bytes").get<std::uint64_t>()};
            if (!safe_relative_path(std::filesystem::path{file.relative_path})) {
                return failure(domain::ErrorCode::invalid_input, "Backup contains an unsafe path");
            }
            if (contains_file(manifest, file.relative_path)) {
                return failure(domain::ErrorCode::invalid_input, "Backup contains duplicate files");
            }
            manifest.files.push_back(std::move(file));
        }
        if (manifest.format_version != domain::kProjectBackupFormatVersion ||
            !contains_file(manifest, "shekinah.sqlite")) {
            return failure(domain::ErrorCode::invalid_input, "Backup manifest is incomplete");
        }
        return domain::Result<domain::ProjectBackupManifest>::ok(std::move(manifest));
    } catch (const nlohmann::json::exception&) {
        return failure(domain::ErrorCode::invalid_input, "Backup manifest is malformed");
    }
}

domain::Status write_manifest(
    const std::filesystem::path& manifest_path,
    const domain::ProjectBackupManifest& manifest) {
    std::ofstream output{manifest_path};
    if (!output) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not create backup manifest"});
    }
    nlohmann::json files = nlohmann::json::array();
    for (const auto& file : manifest.files) {
        files.push_back({{"path", file.relative_path}, {"size_bytes", file.size_bytes}});
    }
    output << nlohmann::json{
                    {"format", kManifestFormat},
                    {"format_version", manifest.format_version},
                    {"project_title", manifest.project_title},
                    {"files", std::move(files)}}
                    .dump(2);
    if (!output) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not write backup manifest"});
    }
    return domain::success();
}

std::filesystem::path temporary_bundle_path(const std::filesystem::path& destination) {
    const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    return destination.parent_path() /
           (destination.filename().string() + ".tmp-" + std::to_string(tick));
}

}  // namespace

domain::Result<domain::ProjectBackupManifest> ProjectBackupService::inspect_project(
    const std::filesystem::path& project_root) const {
    std::error_code error;
    if (!std::filesystem::is_directory(project_root, error) || error) {
        return failure(domain::ErrorCode::invalid_input, "Project root is not a directory");
    }
    const auto database = project_root / "shekinah.sqlite";
    const auto assets = project_root / "assets";
    if (!std::filesystem::is_regular_file(database, error) || error ||
        !std::filesystem::is_directory(assets, error) || error) {
        return failure(domain::ErrorCode::invalid_input, "Project is missing its database or assets directory");
    }

    domain::ProjectBackupManifest manifest;
    manifest.project_title = project_root.filename().string();
    manifest.files.push_back({"shekinah.sqlite", std::filesystem::file_size(database, error)});
    if (error) {
        return failure(domain::ErrorCode::io_failure, "Could not inspect project database");
    }
    for (std::filesystem::recursive_directory_iterator iterator{assets, error}, end;
         iterator != end && !error;
         iterator.increment(error)) {
        const auto& entry = *iterator;
        if (entry.is_symlink(error) || error) {
            return failure(domain::ErrorCode::invalid_input, "Project assets cannot contain symlinks");
        }
        if (entry.is_directory(error)) {
            continue;
        }
        if (error || !entry.is_regular_file(error) || error) {
            return failure(domain::ErrorCode::invalid_input,
                           "Project assets contain an unsupported entry");
        }
        const auto relative = entry.path().lexically_relative(project_root).generic_string();
        manifest.files.push_back({relative, entry.file_size(error)});
        if (error) {
            return failure(domain::ErrorCode::io_failure, "Could not inspect project asset");
        }
    }
    if (error) {
        return failure(domain::ErrorCode::io_failure, "Could not enumerate project assets");
    }
    return domain::Result<domain::ProjectBackupManifest>::ok(std::move(manifest));
}

domain::Result<domain::ProjectBackupManifest> ProjectBackupService::inspect_bundle(
    const std::filesystem::path& bundle_root) const {
    std::error_code error;
    if (!std::filesystem::is_directory(bundle_root, error) || error) {
        return failure(domain::ErrorCode::invalid_input, "Backup bundle is not a directory");
    }
    const auto decoded = decode_manifest(bundle_root / kManifestFileName);
    if (!decoded) {
        return decoded;
    }
    for (const auto& file : decoded->files) {
        const auto path = bundle_root / std::filesystem::path{file.relative_path};
        if (!std::filesystem::is_regular_file(path, error) || error ||
            std::filesystem::file_size(path, error) != file.size_bytes || error) {
            return failure(domain::ErrorCode::invalid_input,
                           "Backup file is missing or has the wrong size");
        }
    }
    return decoded;
}

domain::Status ProjectBackupService::export_project(
    const std::filesystem::path& project_root,
    const std::filesystem::path& bundle_root) const {
    const auto inspected = inspect_project(project_root);
    if (!inspected) {
        return domain::Status::fail(inspected.error());
    }
    std::error_code error;
    if (std::filesystem::exists(bundle_root, error) || error) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "Backup destination already exists"});
    }
    if (bundle_root.empty() || bundle_root.filename().empty()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "Backup destination is invalid"});
    }
    if (!std::filesystem::create_directories(bundle_root.parent_path(), error) && error) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not create backup destination parent"});
    }

    const auto temporary = temporary_bundle_path(bundle_root);
    std::filesystem::remove_all(temporary, error);
    error.clear();
    std::filesystem::create_directories(temporary / "assets", error);
    if (error) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not create temporary backup"});
    }
    const auto cleanup = [&] {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary, cleanup_error);
    };
    for (const auto& file : inspected->files) {
        const auto source = project_root / std::filesystem::path{file.relative_path};
        const auto target = temporary / std::filesystem::path{file.relative_path};
        std::filesystem::create_directories(target.parent_path(), error);
        if (error || !std::filesystem::copy_file(
                          source, target, std::filesystem::copy_options::overwrite_existing, error) ||
            error) {
            cleanup();
            return domain::Status::fail(
                {domain::ErrorCode::io_failure, "Could not copy project file to backup"});
        }
    }
    if (const auto written = write_manifest(temporary / kManifestFileName, *inspected); !written) {
        cleanup();
        return written;
    }
    std::filesystem::rename(temporary, bundle_root, error);
    if (error) {
        cleanup();
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not finalize backup destination"});
    }
    return domain::success();
}

domain::Status ProjectBackupService::restore_project(
    const std::filesystem::path& bundle_root,
    const std::filesystem::path& project_root) const {
    const auto inspected = inspect_bundle(bundle_root);
    if (!inspected) {
        return domain::Status::fail(inspected.error());
    }
    std::error_code error;
    if (project_root.empty() || project_root.filename().empty()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "Restore destination is invalid"});
    }
    if (std::filesystem::exists(project_root, error) || error) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "Restore destination already exists"});
    }
    if (!std::filesystem::create_directories(project_root.parent_path(), error) && error) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not create restore destination parent"});
    }

    const auto temporary = temporary_bundle_path(project_root);
    std::filesystem::remove_all(temporary, error);
    error.clear();
    std::filesystem::create_directories(temporary / "assets", error);
    if (error) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not create temporary restore"});
    }
    const auto cleanup = [&] {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary, cleanup_error);
    };
    for (const auto& file : inspected->files) {
        const auto source = bundle_root / std::filesystem::path{file.relative_path};
        const auto target = temporary / std::filesystem::path{file.relative_path};
        std::filesystem::create_directories(target.parent_path(), error);
        if (error || !std::filesystem::copy_file(
                          source, target, std::filesystem::copy_options::overwrite_existing, error) ||
            error) {
            cleanup();
            return domain::Status::fail(
                {domain::ErrorCode::io_failure, "Could not copy backup file to project"});
        }
    }
    std::filesystem::rename(temporary, project_root, error);
    if (error) {
        cleanup();
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not finalize restored project"});
    }
    return domain::success();
}

std::filesystem::path ProjectBackupService::autosave_path(
    const std::filesystem::path& project_root) const {
    return project_root.parent_path() /
           (project_root.filename().string() + ".shekinah-autosave");
}

domain::Status ProjectBackupService::autosave_project(
    const std::filesystem::path& project_root) const {
    const auto destination = autosave_path(project_root);
    std::error_code error;
    std::filesystem::remove_all(destination, error);
    if (error) {
        return domain::Status::fail(
            {domain::ErrorCode::io_failure, "Could not replace project autosave"});
    }
    return export_project(project_root, destination);
}

domain::Result<domain::ProjectBackupManifest> ProjectBackupService::inspect_autosave(
    const std::filesystem::path& project_root) const {
    const auto destination = autosave_path(project_root);
    std::error_code error;
    if (!std::filesystem::exists(destination, error)) {
        return domain::Result<domain::ProjectBackupManifest>::fail(
            {domain::ErrorCode::not_found, "No project autosave exists"});
    }
    if (error) {
        return failure(domain::ErrorCode::io_failure, "Could not inspect project autosave");
    }
    return inspect_bundle(destination);
}

}  // namespace shekinah::storage
