#include "asset_import_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

AssetImportCoordinator::AssetImportCoordinator(storage::ProjectSession& session) noexcept
    : session_(session) {}

domain::Result<domain::AssetRecord> AssetImportCoordinator::import_file(
    const std::filesystem::path& source) const {
    return session_.import_asset_file(source);
}

}  // namespace shekinah::ui
