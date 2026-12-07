#include "internal/sqlite_media_repository.hpp"

#include "internal/sqlite_support.hpp"

#include <string_view>
#include <utility>
#include <vector>

namespace shekinah::storage {
namespace {

using sqlite_internal::Statement;
using sqlite_internal::bind_text;
using sqlite_internal::sqlite_failure;
using sqlite_internal::step_done;

domain::Result<domain::MediaCue> read_media(const Statement& statement,
                                            const domain::MediaId& id) {
    const auto* raw_title = sqlite3_column_text(statement.get(), 0);
    const auto* raw_asset = sqlite3_column_text(statement.get(), 1);
    if (raw_title == nullptr || raw_asset == nullptr) {
        return domain::Result<domain::MediaCue>::fail(
            {domain::ErrorCode::storage_failure, "Media cue contains NULL metadata"});
    }
    return domain::Result<domain::MediaCue>::ok(domain::MediaCue{
        id,
        reinterpret_cast<const char*>(raw_title),
        domain::AssetId{reinterpret_cast<const char*>(raw_asset)},
    });
}

}  // namespace

domain::Result<domain::MediaCue> SqliteMediaRepository::save_media(
    const domain::MediaCue& media) {
    if (media.id.empty() || media.title.empty() || media.asset.empty()) {
        return domain::Result<domain::MediaCue>::fail(
            {domain::ErrorCode::invalid_input, "A media cue needs an id, title, and asset"});
    }

    const auto status = store_.transaction([&](sqlite3* database) {
        Statement statement{database,
                            "INSERT INTO media_cues(id,title,asset_id) VALUES(?1,?2,?3) "
                            "ON CONFLICT(id) DO UPDATE SET title=excluded.title, "
                            "asset_id=excluded.asset_id, archived=0;"};
        if (!statement.ready()) {
            return sqlite_failure(database, "Could not prepare media cue save");
        }
        if (const auto bound = bind_text(statement, 1, media.id.value); !bound) {
            return bound;
        }
        if (const auto bound = bind_text(statement, 2, media.title); !bound) {
            return bound;
        }
        if (const auto bound = bind_text(statement, 3, media.asset.value); !bound) {
            return bound;
        }
        return step_done(statement, "Media cue save failed");
    });

    if (!status) {
        return domain::Result<domain::MediaCue>::fail(status.error());
    }
    return domain::Result<domain::MediaCue>::ok(media);
}

domain::Result<domain::MediaCue> SqliteMediaRepository::load_media(
    const domain::MediaId& id) const {
    if (id.empty()) {
        return domain::Result<domain::MediaCue>::fail(
            {domain::ErrorCode::invalid_input, "A media cue id is required"});
    }
    Statement statement{store_.native_handle(),
                        "SELECT title,asset_id FROM media_cues "
                        "WHERE id=?1 AND archived=0 LIMIT 1;"};
    if (!statement.ready()) {
        return domain::Result<domain::MediaCue>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare media cue load"});
    }
    if (const auto bound = bind_text(statement, 1, id.value); !bound) {
        return domain::Result<domain::MediaCue>::fail(bound.error());
    }
    if (sqlite3_step(statement.get()) != SQLITE_ROW) {
        return domain::Result<domain::MediaCue>::fail(
            {domain::ErrorCode::not_found, "Media cue was not found"});
    }
    return read_media(statement, id);
}

domain::Result<std::vector<domain::MediaCue>> SqliteMediaRepository::list_media() const {
    Statement statement{store_.native_handle(),
                        "SELECT id,title,asset_id FROM media_cues WHERE archived=0 "
                        "ORDER BY title COLLATE NOCASE ASC, id ASC;"};
    if (!statement.ready()) {
        return domain::Result<std::vector<domain::MediaCue>>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare media cue listing"});
    }

    std::vector<domain::MediaCue> media;
    int result = SQLITE_ROW;
    while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
        const auto* raw_id = sqlite3_column_text(statement.get(), 0);
        const auto* raw_title = sqlite3_column_text(statement.get(), 1);
        const auto* raw_asset = sqlite3_column_text(statement.get(), 2);
        if (raw_id == nullptr || raw_title == nullptr || raw_asset == nullptr) {
            return domain::Result<std::vector<domain::MediaCue>>::fail(
                {domain::ErrorCode::storage_failure, "Media listing contains NULL metadata"});
        }
        media.push_back(domain::MediaCue{
            domain::MediaId{reinterpret_cast<const char*>(raw_id)},
            reinterpret_cast<const char*>(raw_title),
            domain::AssetId{reinterpret_cast<const char*>(raw_asset)},
        });
    }
    if (result != SQLITE_DONE) {
        return domain::Result<std::vector<domain::MediaCue>>::fail(
            {domain::ErrorCode::storage_failure, "Could not iterate media cue listing"});
    }
    return domain::Result<std::vector<domain::MediaCue>>::ok(std::move(media));
}

}  // namespace shekinah::storage
