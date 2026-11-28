#pragma once

#include "shekinah/application/song_reflow.hpp"
#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace shekinah::storage {

class ProjectStore;
class AssetImporter;
class AssetRepository;
class ContentArchiveRepository;
class SermonRepository;
class SermonDeckImporter;
class ServiceOrderRepository;
class SongRepository;

class ProjectSession final {
public:
    ProjectSession();
    ProjectSession(const ProjectSession&) = delete;
    ProjectSession& operator=(const ProjectSession&) = delete;
    ProjectSession(ProjectSession&&) = delete;
    ProjectSession& operator=(ProjectSession&&) = delete;
    ~ProjectSession();

    domain::Status open(const std::filesystem::path& root);
    void close() noexcept;

    domain::Result<domain::AssetRecord> import_asset_file(
        const std::filesystem::path& source);
    domain::Result<domain::SermonDeck> import_sermon_files(
        domain::SermonId id,
        std::string title,
        std::vector<std::filesystem::path> sources,
        bool preserve_order = false);
    domain::Result<std::vector<domain::AssetRecord>> list_assets() const;
    domain::Result<domain::AssetRecord> load_asset(const domain::AssetId& id) const;
    domain::Result<std::filesystem::path> resolve_asset_path(const domain::AssetId& id) const;
    domain::Result<domain::Song> save_song(const domain::Song& song);
    domain::Result<domain::Song> load_song(const domain::SongId& id) const;
    domain::Result<application::SongReflowDocument> load_song_reflow(
        const domain::SongId& id) const;
    domain::Result<std::vector<domain::Song>> list_songs() const;
    domain::Result<domain::SermonDeck> save_sermon(const domain::SermonDeck& sermon);
    domain::Result<domain::SermonDeck> load_sermon(const domain::SermonId& id) const;
    domain::Result<std::vector<domain::SermonDeck>> list_sermons() const;
    domain::Status ensure_service_order(const domain::ServiceOrderId& id, std::string title);
    domain::Result<domain::ServiceOrderItem> append_to_service_order(
        const domain::ServiceOrderId& order_id, domain::ContentRef content);
    domain::Status remove_service_order_item(const domain::ServiceOrderItemId& item_id);
    domain::Status move_service_order_item(
        const domain::ServiceOrderItemId& item_id, std::int64_t target_ordinal);
    domain::Result<std::vector<domain::ServiceOrderItem>> load_service_order(
        const domain::ServiceOrderId& order_id) const;

    [[nodiscard]] bool is_open() const noexcept { return store_ != nullptr; }
    [[nodiscard]] const std::filesystem::path& root() const noexcept { return root_; }
    [[nodiscard]] SongRepository* songs() noexcept;
    [[nodiscard]] const SongRepository* songs() const noexcept;
    [[nodiscard]] SermonRepository* sermons() noexcept;
    [[nodiscard]] const SermonRepository* sermons() const noexcept;
    [[nodiscard]] AssetRepository* assets() noexcept;
    [[nodiscard]] const AssetRepository* assets() const noexcept;
    [[nodiscard]] ServiceOrderRepository* service_orders() noexcept;
    [[nodiscard]] const ServiceOrderRepository* service_orders() const noexcept;
    [[nodiscard]] ContentArchiveRepository* content_archive() noexcept;
    [[nodiscard]] const ContentArchiveRepository* content_archive() const noexcept;

private:
    std::filesystem::path root_;
    std::unique_ptr<ProjectStore> store_;
    std::unique_ptr<SongRepository> songs_;
    std::unique_ptr<SermonRepository> sermons_;
    std::unique_ptr<AssetRepository> assets_;
    std::unique_ptr<ServiceOrderRepository> service_orders_;
    std::unique_ptr<ContentArchiveRepository> content_archive_;
    std::unique_ptr<AssetImporter> asset_importer_;
    std::unique_ptr<SermonDeckImporter> sermon_importer_;
};

}  // namespace shekinah::storage
