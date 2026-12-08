#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <filesystem>

namespace shekinah::storage {

class ProjectBackupService final {
public:
    [[nodiscard]] domain::Result<domain::ProjectBackupManifest> inspect_project(
        const std::filesystem::path& project_root) const;
    [[nodiscard]] domain::Result<domain::ProjectBackupManifest> inspect_bundle(
        const std::filesystem::path& bundle_root) const;
    [[nodiscard]] domain::Status export_project(
        const std::filesystem::path& project_root,
        const std::filesystem::path& bundle_root) const;
    [[nodiscard]] domain::Status restore_project(
        const std::filesystem::path& bundle_root,
        const std::filesystem::path& project_root) const;
    [[nodiscard]] std::filesystem::path autosave_path(
        const std::filesystem::path& project_root) const;
    [[nodiscard]] domain::Status autosave_project(
        const std::filesystem::path& project_root) const;
    [[nodiscard]] domain::Result<domain::ProjectBackupManifest> inspect_autosave(
        const std::filesystem::path& project_root) const;
};

}  // namespace shekinah::storage
