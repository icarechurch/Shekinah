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
class MediaRepository;
class SermonRepository;
class SermonDeckImporter;
class PlaylistRepository;
class ServiceOrderRepository;
class SongRepository;
class StageNotesRepository;
class StageTimerRepository;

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
    domain::Result<domain::MediaCue> save_media(const domain::MediaCue& media);
    domain::Result<domain::MediaCue> load_media(const domain::MediaId& id) const;
    domain::Result<std::vector<domain::MediaCue>> list_media() const;
    domain::Result<domain::StageNotes> load_stage_notes() const;
    domain::Result<domain::StageNotes> save_stage_notes(const domain::StageNotes& notes);
    domain::Result<domain::StageTimer> load_stage_timer() const;
    domain::Result<domain::StageTimer> save_stage_timer(const domain::StageTimer& timer);
    domain::Result<std::vector<domain::Playlist>> list_playlists() const;
    domain::Status ensure_playlist(const domain::PlaylistId& id, std::string title);
    domain::Result<domain::Playlist> create_playlist(
        const domain::PlaylistId& id, std::string title);
    domain::Status rename_playlist(const domain::PlaylistId& id, std::string title);
    domain::Status delete_playlist(const domain::PlaylistId& id);
    domain::Result<domain::PlaylistItem> append_to_playlist(
        const domain::PlaylistId& playlist_id, domain::ContentRef content);
    domain::Status remove_playlist_item(const domain::PlaylistItemId& item_id);
    domain::Status move_playlist_item(
        const domain::PlaylistItemId& item_id, std::int64_t target_ordinal);
    domain::Result<std::vector<domain::PlaylistItem>> load_playlist(
        const domain::PlaylistId& playlist_id) const;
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

private:
    std::filesystem::path root_;
    std::unique_ptr<ProjectStore> store_;
    std::unique_ptr<SongRepository> songs_;
    std::unique_ptr<SermonRepository> sermons_;
    std::unique_ptr<MediaRepository> media_;
    std::unique_ptr<AssetRepository> assets_;
    std::unique_ptr<PlaylistRepository> playlists_;
    std::unique_ptr<ServiceOrderRepository> service_orders_;
    std::unique_ptr<ContentArchiveRepository> content_archive_;
    std::unique_ptr<AssetImporter> asset_importer_;
    std::unique_ptr<SermonDeckImporter> sermon_importer_;
    std::unique_ptr<StageNotesRepository> stage_notes_;
    std::unique_ptr<StageTimerRepository> stage_timer_;
};

}  // namespace shekinah::storage
