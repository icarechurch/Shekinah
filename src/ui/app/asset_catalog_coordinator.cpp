#include "asset_catalog_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

#include <filesystem>

namespace shekinah::ui {

AssetCatalogCoordinator::AssetCatalogCoordinator(storage::ProjectSession& session) noexcept
    : session_(session) {}

bool AssetCatalogCoordinator::available() const noexcept {
    return session_.is_open();
}

domain::Result<std::vector<domain::AssetRecord>> AssetCatalogCoordinator::list() const {
    return session_.list_assets();
}

domain::Result<domain::AssetRecord> AssetCatalogCoordinator::load(
    const domain::AssetId& id) const {
    return session_.load_asset(id);
}

std::optional<std::string> AssetCatalogCoordinator::filename(
    const domain::AssetId& id) const {
    const auto asset = load(id);
    if (!asset) {
        return std::nullopt;
    }
    const auto filename = std::filesystem::path{asset->relative_path}.filename().string();
    return filename.empty() ? asset->relative_path : filename;
}

}  // namespace shekinah::ui
