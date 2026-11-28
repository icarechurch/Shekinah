#include "shekinah/storage/project_session.hpp"

#include "internal/sqlite_asset_repository.hpp"
#include "internal/sqlite_content_archive_repository.hpp"
#include "internal/sqlite_sermon_repository.hpp"
#include "internal/sqlite_service_order_repository.hpp"
#include "internal/sqlite_song_repository.hpp"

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
    assets_ = std::make_unique<SqliteAssetRepository>(*store_);
    service_orders_ = std::make_unique<SqliteServiceOrderRepository>(*store_);
    content_archive_ = std::make_unique<SqliteContentArchiveRepository>(*store_);
    asset_importer_ = std::make_unique<AssetImporter>(*store_);
    sermon_importer_ = std::make_unique<SermonDeckImporter>(*store_, *sermons());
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

void ProjectSession::close() noexcept {
    sermon_importer_.reset();
    asset_importer_.reset();
    content_archive_.reset();
    service_orders_.reset();
    assets_.reset();
    sermons_.reset();
    songs_.reset();
    store_.reset();
    root_.clear();
}

SongRepository* ProjectSession::songs() noexcept {
    return songs_.get();
}

const SongRepository* ProjectSession::songs() const noexcept {
    return songs_.get();
}

SermonRepository* ProjectSession::sermons() noexcept {
    return sermons_.get();
}

const SermonRepository* ProjectSession::sermons() const noexcept {
    return sermons_.get();
}

AssetRepository* ProjectSession::assets() noexcept {
    return assets_.get();
}

const AssetRepository* ProjectSession::assets() const noexcept {
    return assets_.get();
}

ServiceOrderRepository* ProjectSession::service_orders() noexcept {
    return service_orders_.get();
}

const ServiceOrderRepository* ProjectSession::service_orders() const noexcept {
    return service_orders_.get();
}

ContentArchiveRepository* ProjectSession::content_archive() noexcept {
    return content_archive_.get();
}

const ContentArchiveRepository* ProjectSession::content_archive() const noexcept {
    return content_archive_.get();
}

}  // namespace shekinah::storage
