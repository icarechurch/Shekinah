#include "internal/sqlite_playlist_repository.hpp"

#include "internal/sqlite_support.hpp"

#include <utility>

namespace shekinah::storage {

domain::Result<std::vector<domain::Playlist>> SqlitePlaylistRepository::list_playlists() const {
    sqlite_internal::Statement statement{
        store_.native_handle(),
        "SELECT id,title FROM service_orders ORDER BY created_at ASC,id ASC;"};
    if (!statement.ready()) {
        return domain::Result<std::vector<domain::Playlist>>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare playlist listing"});
    }

    std::vector<domain::Playlist> playlists;
    while (sqlite3_step(statement.get()) == SQLITE_ROW) {
        const auto* raw_id = sqlite3_column_text(statement.get(), 0);
        const auto* raw_title = sqlite3_column_text(statement.get(), 1);
        if (raw_id == nullptr || raw_title == nullptr) {
            return domain::Result<std::vector<domain::Playlist>>::fail(
                {domain::ErrorCode::storage_failure, "Playlist row contains NULL text"});
        }
        playlists.push_back(domain::Playlist{
            domain::PlaylistId{reinterpret_cast<const char*>(raw_id)},
            reinterpret_cast<const char*>(raw_title)});
    }
    return domain::Result<std::vector<domain::Playlist>>::ok(std::move(playlists));
}

domain::Status SqlitePlaylistRepository::ensure_playlist(
    const domain::PlaylistId& id, std::string title) {
    if (id.empty() || title.empty()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "A playlist needs a non-empty id and title"});
    }

    return store_.transaction([&](sqlite3* database) {
        sqlite_internal::Statement statement{
            database,
            "INSERT INTO service_orders(id,title) VALUES(?1,?2) "
            "ON CONFLICT(id) DO UPDATE SET title=excluded.title;"};
        if (!statement.ready()) {
            return sqlite_internal::sqlite_failure(database, "Could not prepare playlist save");
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 1, id.value); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 2, title); !bound) {
            return bound;
        }
        return sqlite_internal::step_done(statement, "Playlist save failed");
    });
}

domain::Result<domain::Playlist> SqlitePlaylistRepository::create_playlist(
    const domain::PlaylistId& id, std::string title) {
    if (id.empty() || title.empty()) {
        return domain::Result<domain::Playlist>::fail(
            {domain::ErrorCode::invalid_input, "A playlist needs a non-empty id and title"});
    }

    const auto status = store_.transaction([&](sqlite3* database) {
        sqlite_internal::Statement collision{
            database,
            "SELECT 1 FROM service_orders "
            "WHERE title=?1 COLLATE NOCASE LIMIT 1;"};
        if (!collision.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist title lookup");
        }
        if (const auto bound = sqlite_internal::bind_text(collision, 1, title); !bound) {
            return bound;
        }
        if (sqlite3_step(collision.get()) == SQLITE_ROW) {
            return domain::Status::fail(
                {domain::ErrorCode::invalid_input, "Playlist title already exists"});
        }

        sqlite_internal::Statement statement{
            database, "INSERT INTO service_orders(id,title) VALUES(?1,?2);"};
        if (!statement.ready()) {
            return sqlite_internal::sqlite_failure(database, "Could not prepare playlist create");
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 1, id.value); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 2, title); !bound) {
            return bound;
        }
        return sqlite_internal::step_done(statement, "Playlist create failed");
    });
    if (!status) {
        return domain::Result<domain::Playlist>::fail(status.error());
    }
    return domain::Result<domain::Playlist>::ok(domain::Playlist{id, std::move(title)});
}

}  // namespace shekinah::storage
