#include "shekinah/storage/project_store.hpp"

#include "project_store_schema.hpp"

#include <iterator>
#include <string>
#include <utility>

namespace {

bool column_exists(sqlite3* database, const char* table, const char* column) {
    const std::string query = std::string{"PRAGMA table_info("} + table + ");";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(database, query.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    bool found = false;
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const auto* raw_name = sqlite3_column_text(statement, 1);
        if (raw_name != nullptr && std::string{reinterpret_cast<const char*>(raw_name)} == column) {
            found = true;
            break;
        }
    }
    sqlite3_finalize(statement);
    return found;
}

}  // namespace

namespace shekinah::storage {

domain::Status ProjectStore::migrate() {
    if (const auto status = execute("BEGIN IMMEDIATE;"); !status) {
        return status;
    }
    if (const auto status = execute(project_store_internal::kSchema); !status) {
        execute("ROLLBACK;");
        return status;
    }
    if (schema_version() < 1) {
        if (const auto status = execute("INSERT OR IGNORE INTO schema_migrations(version) VALUES(1);");
            !status) {
            execute("ROLLBACK;");
            return status;
        }
    }
    if (schema_version() < 2) {
        if (!column_exists(database_, "assets", "size_bytes")) {
            if (const auto status = execute(
                    "ALTER TABLE assets ADD COLUMN size_bytes INTEGER NOT NULL DEFAULT 0;");
                !status) {
                execute("ROLLBACK;");
                return status;
            }
        }
        if (const auto status = execute("INSERT OR IGNORE INTO schema_migrations(version) VALUES(2);");
            !status) {
            execute("ROLLBACK;");
            return status;
        }
    }
    if (schema_version() < 3) {
        const std::pair<const char*, const char*> columns[] = {
            {"songs", "default_transition_type"},
            {"songs", "default_transition_duration_ms"},
            {"song_slides", "transition_type"},
            {"song_slides", "transition_duration_ms"},
        };
        const char* definitions[] = {
            "ALTER TABLE songs ADD COLUMN default_transition_type INTEGER;",
            "ALTER TABLE songs ADD COLUMN default_transition_duration_ms INTEGER;",
            "ALTER TABLE song_slides ADD COLUMN transition_type INTEGER;",
            "ALTER TABLE song_slides ADD COLUMN transition_duration_ms INTEGER;",
        };
        for (std::size_t index = 0; index != std::size(columns); ++index) {
            if (column_exists(database_, columns[index].first, columns[index].second)) {
                continue;
            }
            if (const auto status = execute(definitions[index]); !status) {
                execute("ROLLBACK;");
                return status;
            }
        }
        if (const auto status = execute("INSERT OR IGNORE INTO schema_migrations(version) VALUES(3);");
            !status) {
            execute("ROLLBACK;");
            return status;
        }
    }
    if (schema_version() < 4) {
        const std::pair<const char*, const char*> columns[] = {
            {"song_slides", "text_font_family"},
            {"song_slides", "text_font_size_px"},
            {"song_slides", "text_bold"},
            {"song_slides", "text_italic"},
            {"song_slides", "text_alignment"},
        };
        const char* definitions[] = {
            "ALTER TABLE song_slides ADD COLUMN text_font_family TEXT NOT NULL DEFAULT '';",
            "ALTER TABLE song_slides ADD COLUMN text_font_size_px INTEGER NOT NULL DEFAULT 0;",
            "ALTER TABLE song_slides ADD COLUMN text_bold INTEGER NOT NULL DEFAULT 1;",
            "ALTER TABLE song_slides ADD COLUMN text_italic INTEGER NOT NULL DEFAULT 0;",
            "ALTER TABLE song_slides ADD COLUMN text_alignment INTEGER NOT NULL DEFAULT 1;",
        };
        for (std::size_t index = 0; index != std::size(columns); ++index) {
            if (column_exists(database_, columns[index].first, columns[index].second)) {
                continue;
            }
            if (const auto status = execute(definitions[index]); !status) {
                execute("ROLLBACK;");
                return status;
            }
        }
        if (const auto status = execute("INSERT OR IGNORE INTO schema_migrations(version) VALUES(4);");
            !status) {
            execute("ROLLBACK;");
            return status;
        }
    }
    if (const auto status = execute("COMMIT;"); !status) {
        execute("ROLLBACK;");
        return status;
    }
    return domain::success();
}

domain::Status ProjectStore::transaction(
    const std::function<domain::Status(sqlite3*)>& operation) {
    if (const auto status = execute("BEGIN IMMEDIATE;"); !status) {
        return status;
    }
    const auto result = operation(database_);
    if (!result) {
        execute("ROLLBACK;");
        return result;
    }
    if (const auto commit = execute("COMMIT;"); !commit) {
        execute("ROLLBACK;");
        return commit;
    }
    return domain::success();
}

int ProjectStore::schema_version() const {
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(database_, "SELECT COALESCE(MAX(version), 0) FROM schema_migrations;", -1,
                           &statement, nullptr) != SQLITE_OK) {
        return 0;
    }
    const auto result = sqlite3_step(statement) == SQLITE_ROW ? sqlite3_column_int(statement, 0) : 0;
    sqlite3_finalize(statement);
    return result;
}

bool ProjectStore::table_exists(std::string_view name) const {
    sqlite3_stmt* statement = nullptr;
    constexpr char query[] = "SELECT 1 FROM sqlite_master WHERE type='table' AND name=?1 LIMIT 1;";
    if (sqlite3_prepare_v2(database_, query, -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(statement, 1, name.data(), static_cast<int>(name.size()), SQLITE_TRANSIENT);
    const auto exists = sqlite3_step(statement) == SQLITE_ROW;
    sqlite3_finalize(statement);
    return exists;
}

}  // namespace shekinah::storage
