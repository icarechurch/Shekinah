#include "internal/sqlite_playlist_repository.hpp"

#include "internal/sqlite_support.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace shekinah::storage {
namespace {

domain::Result<bool> content_exists(sqlite3* database, const domain::ContentRef& content) {
    const char* query = content.kind == domain::ContentKind::song
                             ? "SELECT 1 FROM songs WHERE id=?1 AND archived=0 LIMIT 1;"
                             : content.kind == domain::ContentKind::sermon
                                 ? "SELECT 1 FROM sermon_decks WHERE id=?1 AND archived=0 LIMIT 1;"
                                 : "SELECT 1 FROM media_cues WHERE id=?1 AND archived=0 LIMIT 1;";
    sqlite_internal::Statement statement{database, query};
    if (!statement.ready()) {
        return domain::Result<bool>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare content lookup"});
    }
    const auto id = content.kind == domain::ContentKind::song
                        ? std::get<domain::SongId>(content.id).value
                        : content.kind == domain::ContentKind::sermon
                            ? std::get<domain::SermonId>(content.id).value
                            : std::get<domain::MediaId>(content.id).value;
    if (const auto bound = sqlite_internal::bind_text(statement, 1, id); !bound) {
        return domain::Result<bool>::fail(bound.error());
    }
    return domain::Result<bool>::ok(sqlite3_step(statement.get()) == SQLITE_ROW);
}

}  // namespace

domain::Result<domain::PlaylistItem> SqlitePlaylistRepository::append_to_playlist(
    const domain::PlaylistId& playlist_id, domain::ContentRef content) {
    if (playlist_id.empty()) {
        return domain::Result<domain::PlaylistItem>::fail(
            {domain::ErrorCode::invalid_input, "A playlist id is required"});
    }

    std::optional<domain::PlaylistItem> item;
    const auto status = store_.transaction([&](sqlite3* database) {
        sqlite_internal::Statement playlist_lookup{
            database, "SELECT 1 FROM service_orders WHERE id=?1 LIMIT 1;"};
        if (!playlist_lookup.ready()) {
            return sqlite_internal::sqlite_failure(database, "Could not prepare playlist lookup");
        }
        if (const auto bound = sqlite_internal::bind_text(playlist_lookup, 1, playlist_id.value);
            !bound) {
            return bound;
        }
        if (sqlite3_step(playlist_lookup.get()) != SQLITE_ROW) {
            return domain::Status::fail(
                {domain::ErrorCode::not_found, "Playlist was not found"});
        }

        const auto exists = content_exists(database, content);
        if (!exists) {
            return domain::Status::fail(exists.error());
        }
        if (!*exists) {
            return domain::Status::fail(
                {domain::ErrorCode::not_found, "Reusable content was not found"});
        }

        sqlite_internal::Statement ordinal_lookup{
            database,
            "SELECT COALESCE(MAX(ordinal), -1) + 1 FROM service_order_items "
            "WHERE service_order_id=?1;"};
        if (!ordinal_lookup.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist ordinal lookup");
        }
        if (const auto bound = sqlite_internal::bind_text(ordinal_lookup, 1, playlist_id.value);
            !bound) {
            return bound;
        }
        if (sqlite3_step(ordinal_lookup.get()) != SQLITE_ROW) {
            return sqlite_internal::sqlite_failure(
                database, "Could not read playlist ordinal");
        }
        const auto ordinal = sqlite3_column_int64(ordinal_lookup.get(), 0);
        const auto item_id = domain::PlaylistItemId{
            playlist_id.value + "-item-" + std::to_string(ordinal)};
        const auto kind = content.kind == domain::ContentKind::song
                              ? "song"
                              : content.kind == domain::ContentKind::sermon ? "sermon" : "media";
        const auto content_id = content.kind == domain::ContentKind::song
                                    ? std::get<domain::SongId>(content.id).value
                                    : content.kind == domain::ContentKind::sermon
                                        ? std::get<domain::SermonId>(content.id).value
                                        : std::get<domain::MediaId>(content.id).value;

        sqlite_internal::Statement insert{
            database,
            "INSERT INTO service_order_items(id,service_order_id,content_kind,content_id,ordinal) "
            "VALUES(?1,?2,?3,?4,?5);"};
        if (!insert.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist item save");
        }
        if (const auto bound = sqlite_internal::bind_text(insert, 1, item_id.value); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_text(insert, 2, playlist_id.value); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_text(insert, 3, kind); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_text(insert, 4, content_id); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_integer(insert, 5, ordinal); !bound) {
            return bound;
        }
        if (const auto stepped = sqlite_internal::step_done(insert, "Playlist item save failed");
            !stepped) {
            return stepped;
        }
        item = domain::PlaylistItem{item_id, std::move(content), ordinal};
        return domain::success();
    });

    if (!status) {
        return domain::Result<domain::PlaylistItem>::fail(status.error());
    }
    return domain::Result<domain::PlaylistItem>::ok(std::move(*item));
}

domain::Status SqlitePlaylistRepository::remove_from_playlist(
    const domain::PlaylistItemId& item_id) {
    return store_.transaction([&](sqlite3* database) {
        sqlite_internal::Statement statement{
            database, "DELETE FROM service_order_items WHERE id=?1;"};
        if (!statement.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist item delete");
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 1, item_id.value); !bound) {
            return bound;
        }
        if (const auto stepped = sqlite_internal::step_done(statement, "Playlist item delete failed");
            !stepped) {
            return stepped;
        }
        if (sqlite3_changes(database) == 0) {
            return domain::Status::fail(
                {domain::ErrorCode::not_found, "Playlist item was not found"});
        }
        return domain::success();
    });
}

domain::Status SqlitePlaylistRepository::move_in_playlist(
    const domain::PlaylistItemId& item_id, std::int64_t target_ordinal) {
    if (item_id.empty() || target_ordinal < 0) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "A playlist move needs an item and non-negative position"});
    }

    return store_.transaction([&](sqlite3* database) {
        sqlite_internal::Statement owner_lookup{
            database,
            "SELECT service_order_id FROM service_order_items WHERE id=?1 LIMIT 1;"};
        if (!owner_lookup.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist move lookup");
        }
        if (const auto bound = sqlite_internal::bind_text(owner_lookup, 1, item_id.value); !bound) {
            return bound;
        }
        if (sqlite3_step(owner_lookup.get()) != SQLITE_ROW) {
            return domain::Status::fail(
                {domain::ErrorCode::not_found, "Playlist item was not found"});
        }
        const auto* raw_playlist_id = sqlite3_column_text(owner_lookup.get(), 0);
        if (raw_playlist_id == nullptr) {
            return domain::Status::fail(
                {domain::ErrorCode::storage_failure, "Playlist item has no owning playlist"});
        }
        const std::string playlist_id{reinterpret_cast<const char*>(raw_playlist_id)};

        sqlite_internal::Statement list{
            database,
            "SELECT id FROM service_order_items WHERE service_order_id=?1 "
            "ORDER BY ordinal ASC,id ASC;"};
        if (!list.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist move list");
        }
        if (const auto bound = sqlite_internal::bind_text(list, 1, playlist_id); !bound) {
            return bound;
        }
        std::vector<std::string> item_ids;
        while (sqlite3_step(list.get()) == SQLITE_ROW) {
            const auto* raw_id = sqlite3_column_text(list.get(), 0);
            if (raw_id == nullptr) {
                return domain::Status::fail(
                    {domain::ErrorCode::storage_failure, "Playlist item has no id"});
            }
            item_ids.emplace_back(reinterpret_cast<const char*>(raw_id));
        }

        const auto current = std::find(item_ids.begin(), item_ids.end(), item_id.value);
        if (current == item_ids.end()) {
            return domain::Status::fail(
                {domain::ErrorCode::not_found, "Playlist item was not found"});
        }
        if (target_ordinal >= static_cast<std::int64_t>(item_ids.size())) {
            return domain::Status::fail(
                {domain::ErrorCode::invalid_input, "Playlist move position is outside the playlist"});
        }
        const auto moved_item = *current;
        item_ids.erase(current);
        item_ids.insert(item_ids.begin() + static_cast<std::ptrdiff_t>(target_ordinal), moved_item);

        sqlite_internal::Statement update{
            database, "UPDATE service_order_items SET ordinal=?1 WHERE id=?2;"};
        if (!update.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist move update");
        }
        for (std::size_t index = 0; index < item_ids.size(); ++index) {
            if (sqlite3_reset(update.get()) != SQLITE_OK ||
                sqlite3_clear_bindings(update.get()) != SQLITE_OK) {
                return sqlite_internal::sqlite_failure(
                    database, "Could not reset playlist move update");
            }
            if (const auto bound = sqlite_internal::bind_integer(
                    update, 1, static_cast<std::int64_t>(index));
                !bound) {
                return bound;
            }
            if (const auto bound = sqlite_internal::bind_text(update, 2, item_ids[index]); !bound) {
                return bound;
            }
            if (const auto stepped = sqlite_internal::step_done(
                    update, "Playlist move update failed");
                !stepped) {
                return stepped;
            }
        }
        return domain::success();
    });
}

domain::Result<std::vector<domain::PlaylistItem>> SqlitePlaylistRepository::load_playlist(
    const domain::PlaylistId& playlist_id) const {
    if (playlist_id.empty()) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(
            {domain::ErrorCode::invalid_input, "A playlist id is required"});
    }

    sqlite_internal::Statement playlist_lookup{
        store_.native_handle(), "SELECT 1 FROM service_orders WHERE id=?1 LIMIT 1;"};
    if (!playlist_lookup.ready()) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare playlist lookup"});
    }
    if (const auto bound = sqlite_internal::bind_text(playlist_lookup, 1, playlist_id.value);
        !bound) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(bound.error());
    }
    if (sqlite3_step(playlist_lookup.get()) != SQLITE_ROW) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(
            {domain::ErrorCode::not_found, "Playlist was not found"});
    }

    sqlite_internal::Statement statement{
        store_.native_handle(),
        "SELECT id,content_kind,content_id,ordinal FROM service_order_items "
        "WHERE service_order_id=?1 ORDER BY ordinal ASC,id ASC;"};
    if (!statement.ready()) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare playlist load"});
    }
    if (const auto bound = sqlite_internal::bind_text(statement, 1, playlist_id.value); !bound) {
        return domain::Result<std::vector<domain::PlaylistItem>>::fail(bound.error());
    }

    std::vector<domain::PlaylistItem> items;
    while (sqlite3_step(statement.get()) == SQLITE_ROW) {
        const auto* raw_item_id = sqlite3_column_text(statement.get(), 0);
        const auto* raw_kind = sqlite3_column_text(statement.get(), 1);
        const auto* raw_content_id = sqlite3_column_text(statement.get(), 2);
        if (raw_item_id == nullptr || raw_kind == nullptr || raw_content_id == nullptr) {
            return domain::Result<std::vector<domain::PlaylistItem>>::fail(
                {domain::ErrorCode::storage_failure, "Playlist row contains NULL text"});
        }
        const std::string kind{reinterpret_cast<const char*>(raw_kind)};
        const std::string content_id{reinterpret_cast<const char*>(raw_content_id)};
        if (kind != "song" && kind != "sermon" && kind != "media") {
            return domain::Result<std::vector<domain::PlaylistItem>>::fail(
                {domain::ErrorCode::storage_failure, "Playlist row has an unknown content kind"});
        }
        const auto content = kind == "song"
                                 ? domain::ContentRef::song(content_id)
                                 : kind == "sermon" ? domain::ContentRef::sermon(content_id)
                                                     : domain::ContentRef::media(content_id);
        items.push_back(domain::PlaylistItem{
            domain::PlaylistItemId{reinterpret_cast<const char*>(raw_item_id)},
            content,
            sqlite3_column_int64(statement.get(), 3),
        });
    }
    return domain::Result<std::vector<domain::PlaylistItem>>::ok(std::move(items));
}

}  // namespace shekinah::storage
