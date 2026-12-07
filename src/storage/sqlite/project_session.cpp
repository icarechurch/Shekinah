#include "shekinah/storage/project_session.hpp"

#include "internal/sqlite_asset_repository.hpp"
#include "internal/sqlite_content_archive_repository.hpp"
#include "internal/sqlite_playlist_repository.hpp"
#include "internal/sqlite_sermon_repository.hpp"
#include "internal/sqlite_media_repository.hpp"
#include "internal/sqlite_service_order_repository.hpp"
#include "internal/sqlite_song_repository.hpp"
#include "internal/sqlite_stage_notes_repository.hpp"
#include "internal/sqlite_stage_timer_repository.hpp"

#include "shekinah/storage/project_store.hpp"
#include "shekinah/storage/asset_importer.hpp"
#include "shekinah/storage/sermon_deck_importer.hpp"

#include <utility>

namespace shekinah::storage {

ProjectSession::ProjectSession() = default;
ProjectSession::~ProjectSession() = default;

domain::Status ProjectSession::open(const std::filesystem::path& root) {
    close();

    auto opened = ProjectStore::create_or_open(root);
    if (!opened) {
        return domain::Status::fail(opened.error());
    }

    store_ = std::make_unique<ProjectStore>(std::move(opened.value()));
    songs_ = std::make_unique<SqliteSongRepository>(*store_);
    sermons_ = std::make_unique<SqliteSermonRepository>(*store_);
    media_ = std::make_unique<SqliteMediaRepository>(*store_);
    stage_notes_ = std::make_unique<SqliteStageNotesRepository>(*store_);
    stage_timer_ = std::make_unique<SqliteStageTimerRepository>(*store_);
    assets_ = std::make_unique<SqliteAssetRepository>(*store_);
    playlists_ = std::make_unique<SqlitePlaylistRepository>(*store_);
    service_orders_ = std::make_unique<SqliteServiceOrderRepository>(*store_);
    content_archive_ = std::make_unique<SqliteContentArchiveRepository>(*store_);
    asset_importer_ = std::make_unique<AssetImporter>(*store_);
    sermon_importer_ = std::make_unique<SermonDeckImporter>(*store_, *sermons_);
    root_ = store_->root();
    return domain::success();
}

domain::Result<domain::AssetRecord> ProjectSession::import_asset_file(
    const std::filesystem::path& source) {
    if (!is_open() || asset_importer_ == nullptr) {
        return domain::Result<domain::AssetRecord>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before importing assets"});
    }
    return asset_importer_->import_file(source);
}

domain::Result<domain::SermonDeck> ProjectSession::import_sermon_files(
    domain::SermonId id,
    std::string title,
    std::vector<std::filesystem::path> sources,
    bool preserve_order) {
    if (!is_open() || sermon_importer_ == nullptr) {
        return domain::Result<domain::SermonDeck>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before importing sermons"});
    }
    return sermon_importer_->import_files(
        std::move(id), std::move(title), std::move(sources), preserve_order);
}

domain::Result<std::vector<domain::AssetRecord>> ProjectSession::list_assets() const {
    if (assets_ == nullptr) {
        return domain::Result<std::vector<domain::AssetRecord>>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before listing assets"});
    }
    return assets_->list_assets();
}

domain::Result<domain::AssetRecord> ProjectSession::load_asset(const domain::AssetId& id) const {
    if (assets_ == nullptr) {
        return domain::Result<domain::AssetRecord>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading assets"});
    }
    return assets_->load_asset(id);
}

domain::Result<std::filesystem::path> ProjectSession::resolve_asset_path(
    const domain::AssetId& id) const {
    if (assets_ == nullptr) {
        return domain::Result<std::filesystem::path>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before resolving asset paths"});
    }
    return assets_->resolve_asset_path(id);
}

domain::Result<domain::Song> ProjectSession::save_song(const domain::Song& song) {
    if (songs_ == nullptr) {
        return domain::Result<domain::Song>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before saving songs"});
    }
    return songs_->save_song(song);
}

domain::Result<domain::Song> ProjectSession::load_song(const domain::SongId& id) const {
    if (songs_ == nullptr) {
        return domain::Result<domain::Song>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading songs"});
    }
    return songs_->load_song(id);
}

domain::Result<application::SongReflowDocument> ProjectSession::load_song_reflow(
    const domain::SongId& id) const {
    if (songs_ == nullptr) {
        return domain::Result<application::SongReflowDocument>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading song text"});
    }
    return songs_->load_song_reflow(id);
}

domain::Result<std::vector<domain::Song>> ProjectSession::list_songs() const {
    if (songs_ == nullptr) {
        return domain::Result<std::vector<domain::Song>>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before listing songs"});
    }
    return songs_->list_songs();
}

domain::Result<domain::SermonDeck> ProjectSession::save_sermon(
    const domain::SermonDeck& sermon) {
    if (sermons_ == nullptr) {
        return domain::Result<domain::SermonDeck>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before saving sermons"});
    }
    return sermons_->save_deck(sermon);
}

domain::Result<domain::SermonDeck> ProjectSession::load_sermon(
    const domain::SermonId& id) const {
    if (sermons_ == nullptr) {
        return domain::Result<domain::SermonDeck>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading sermons"});
    }
    return sermons_->load_deck(id);
}

domain::Result<std::vector<domain::SermonDeck>> ProjectSession::list_sermons() const {
    if (sermons_ == nullptr) {
        return domain::Result<std::vector<domain::SermonDeck>>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before listing sermons"});
    }
    return sermons_->list_decks();
}

domain::Result<domain::MediaCue> ProjectSession::save_media(const domain::MediaCue& media) {
    if (media_ == nullptr) {
        return domain::Result<domain::MediaCue>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before saving media cues"});
    }
    return media_->save_media(media);
}

domain::Result<domain::MediaCue> ProjectSession::load_media(const domain::MediaId& id) const {
    if (media_ == nullptr) {
        return domain::Result<domain::MediaCue>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading media cues"});
    }
    return media_->load_media(id);
}

domain::Result<std::vector<domain::MediaCue>> ProjectSession::list_media() const {
    if (media_ == nullptr) {
        return domain::Result<std::vector<domain::MediaCue>>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before listing media cues"});
    }
    return media_->list_media();
}

domain::Result<domain::StageNotes> ProjectSession::load_stage_notes() const {
    if (stage_notes_ == nullptr) {
        return domain::Result<domain::StageNotes>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading stage notes"});
    }
    return stage_notes_->load_stage_notes();
}

domain::Result<domain::StageNotes> ProjectSession::save_stage_notes(
    const domain::StageNotes& notes) {
    if (stage_notes_ == nullptr) {
        return domain::Result<domain::StageNotes>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before saving stage notes"});
    }
    return stage_notes_->save_stage_notes(notes);
}

domain::Result<domain::StageTimer> ProjectSession::load_stage_timer() const {
    if (stage_timer_ == nullptr) {
        return domain::Result<domain::StageTimer>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading the stage timer"});
    }
    return stage_timer_->load_stage_timer();
}

domain::Result<domain::StageTimer> ProjectSession::save_stage_timer(
    const domain::StageTimer& timer) {
    if (stage_timer_ == nullptr) {
        return domain::Result<domain::StageTimer>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before saving the stage timer"});
    }
    return stage_timer_->save_stage_timer(timer);
}

domain::Result<std::vector<domain::Playlist>> ProjectSession::list_playlists() const {
    if (playlists_ == nullptr) {
        return domain::Result<std::vector<domain::Playlist>>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before listing playlists"});
    }
    return playlists_->list_playlists();
}

domain::Status ProjectSession::ensure_playlist(
    const domain::PlaylistId& id, std::string title) {
    if (playlists_ == nullptr) {
        return domain::Status::fail(
            {domain::ErrorCode::storage_failure, "Open a project before configuring playlists"});
    }
    return playlists_->ensure_playlist(id, std::move(title));
}

domain::Result<domain::Playlist> ProjectSession::create_playlist(
    const domain::PlaylistId& id, std::string title) {
    if (playlists_ == nullptr) {
        return domain::Result<domain::Playlist>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before creating playlists"});
    }
    return playlists_->create_playlist(id, std::move(title));
}

domain::Status ProjectSession::rename_playlist(
    const domain::PlaylistId& id, std::string title) {
    if (playlists_ == nullptr) {
        return domain::Status::fail(
            {domain::ErrorCode::storage_failure, "Open a project before renaming playlists"});
    }
    return playlists_->rename_playlist(id, std::move(title));
}

domain::Status ProjectSession::delete_playlist(const domain::PlaylistId& id) {
    if (playlists_ == nullptr) {
        return domain::Status::fail(
            {domain::ErrorCode::storage_failure, "Open a project before deleting playlists"});
    }
    return playlists_->delete_playlist(id);
}

domain::Result<domain::PlaylistItem> ProjectSession::append_to_playlist(
    const domain::PlaylistId& playlist_id, domain::ContentRef content) {
    if (playlists_ == nullptr) {
        return domain::Result<domain::PlaylistItem>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before editing playlists"});
    }
    return playlists_->append_to_playlist(playlist_id, std::move(content));
}

domain::Status ProjectSession::remove_playlist_item(const domain::PlaylistItemId& item_id) {
    if (playlists_ == nullptr) {
        return domain::Status::fail(
            {domain::ErrorCode::storage_failure, "Open a project before editing playlists"});
    }
    return playlists_->remove_from_playlist(item_id);
}

domain::Status ProjectSession::move_playlist_item(
    const domain::PlaylistItemId& item_id, std::int64_t target_ordinal) {
    if (playlists_ == nullptr) {
        return domain::Status::fail(
            {domain::ErrorCode::storage_failure, "Open a project before editing playlists"});
    }
    return playlists_->move_in_playlist(item_id, target_ordinal);
}

domain::Result<std::vector<domain::PlaylistItem>> ProjectSession::load_playlist(
    const domain::PlaylistId& playlist_id) const {
    if (playlists_ == nullptr) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading playlists"});
    }
    return playlists_->load_playlist(playlist_id);
}

domain::Status ProjectSession::ensure_service_order(
    const domain::ServiceOrderId& id, std::string title) {
    return ensure_playlist(id, std::move(title));
}

domain::Result<domain::ServiceOrderItem> ProjectSession::append_to_service_order(
    const domain::ServiceOrderId& order_id, domain::ContentRef content) {
    return append_to_playlist(order_id, std::move(content));
}

domain::Status ProjectSession::remove_service_order_item(
    const domain::ServiceOrderItemId& item_id) {
    return remove_playlist_item(item_id);
}

domain::Status ProjectSession::move_service_order_item(
    const domain::ServiceOrderItemId& item_id, std::int64_t target_ordinal) {
    return move_playlist_item(item_id, target_ordinal);
}

domain::Result<std::vector<domain::ServiceOrderItem>> ProjectSession::load_service_order(
    const domain::ServiceOrderId& order_id) const {
    return load_playlist(order_id);
}

void ProjectSession::close() noexcept {
    sermon_importer_.reset();
    asset_importer_.reset();
    content_archive_.reset();
    playlists_.reset();
    service_orders_.reset();
    assets_.reset();
    media_.reset();
    stage_timer_.reset();
    stage_notes_.reset();
    sermons_.reset();
    songs_.reset();
    store_.reset();
    root_.clear();
}

}  // namespace shekinah::storage
