#include "internal/sqlite_playlist_repository.hpp"

#include "internal/sqlite_support.hpp"

namespace shekinah::storage {

domain::Status SqlitePlaylistRepository::rename_playlist(
    const domain::PlaylistId& id, std::string title) {
    if (id.empty() || title.empty()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "A playlist needs a non-empty id and title"});
    }

    return store_.transaction([&](sqlite3* database) {
        sqlite_internal::Statement collision{
            database,
            "SELECT 1 FROM service_orders "
            "WHERE title=?1 COLLATE NOCASE AND id<>?2 LIMIT 1;"};
        if (!collision.ready()) {
            return sqlite_internal::sqlite_failure(
                database, "Could not prepare playlist title lookup");
        }
        if (const auto bound = sqlite_internal::bind_text(collision, 1, title); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_text(collision, 2, id.value); !bound) {
            return bound;
        }
        if (sqlite3_step(collision.get()) == SQLITE_ROW) {
            return domain::Status::fail(
                {domain::ErrorCode::invalid_input, "Playlist title already exists"});
        }

        sqlite_internal::Statement statement{
            database, "UPDATE service_orders SET title=?1 WHERE id=?2;"};
        if (!statement.ready()) {
            return sqlite_internal::sqlite_failure(database, "Could not prepare playlist rename");
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 1, title); !bound) {
            return bound;
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 2, id.value); !bound) {
            return bound;
        }
        if (const auto stepped = sqlite_internal::step_done(statement, "Playlist rename failed");
            !stepped) {
            return stepped;
        }
        if (sqlite3_changes(database) == 0) {
            return domain::Status::fail(
                {domain::ErrorCode::not_found, "Playlist was not found"});
        }
        return domain::success();
    });
}

domain::Status SqlitePlaylistRepository::delete_playlist(const domain::PlaylistId& id) {
    if (id.empty()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "A playlist id is required"});
    }

    return store_.transaction([&](sqlite3* database) {
        sqlite_internal::Statement statement{
            database, "DELETE FROM service_orders WHERE id=?1;"};
        if (!statement.ready()) {
            return sqlite_internal::sqlite_failure(database, "Could not prepare playlist delete");
        }
        if (const auto bound = sqlite_internal::bind_text(statement, 1, id.value); !bound) {
            return bound;
        }
        if (const auto stepped = sqlite_internal::step_done(statement, "Playlist delete failed");
            !stepped) {
            return stepped;
        }
        if (sqlite3_changes(database) == 0) {
            return domain::Status::fail(
                {domain::ErrorCode::not_found, "Playlist was not found"});
        }
        return domain::success();
    });
}

}  // namespace shekinah::storage
