#include "internal/sqlite_stage_notes_repository.hpp"

#include "internal/sqlite_support.hpp"

namespace shekinah::storage {
namespace {

using sqlite_internal::Statement;
using sqlite_internal::bind_text;
using sqlite_internal::sqlite_failure;
using sqlite_internal::step_done;

constexpr char kStageNotesKey[] = "stage.notes";

}  // namespace

domain::Result<domain::StageNotes> SqliteStageNotesRepository::load_stage_notes() const {
    Statement statement{store_.native_handle(), "SELECT value FROM settings WHERE key=?1 LIMIT 1;"};
    if (!statement.ready()) {
        return domain::Result<domain::StageNotes>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare stage notes load"});
    }
    if (const auto bound = bind_text(statement, 1, kStageNotesKey); !bound) {
        return domain::Result<domain::StageNotes>::fail(bound.error());
    }
    if (sqlite3_step(statement.get()) != SQLITE_ROW) {
        return domain::Result<domain::StageNotes>::ok(domain::StageNotes{});
    }
    const auto* raw_text = sqlite3_column_text(statement.get(), 0);
    if (raw_text == nullptr) {
        return domain::Result<domain::StageNotes>::fail(
            {domain::ErrorCode::storage_failure, "Stage notes value is NULL"});
    }
    return domain::Result<domain::StageNotes>::ok(domain::StageNotes{
        reinterpret_cast<const char*>(raw_text)});
}

domain::Result<domain::StageNotes> SqliteStageNotesRepository::save_stage_notes(
    const domain::StageNotes& notes) {
    const auto status = store_.transaction([&](sqlite3* database) {
        Statement statement{database,
                            "INSERT INTO settings(key,value) VALUES(?1,?2) "
                            "ON CONFLICT(key) DO UPDATE SET value=excluded.value;"};
        if (!statement.ready()) {
            return sqlite_failure(database, "Could not prepare stage notes save");
        }
        if (const auto bound = bind_text(statement, 1, kStageNotesKey); !bound) {
            return bound;
        }
        if (const auto bound = bind_text(statement, 2, notes.text); !bound) {
            return bound;
        }
        return step_done(statement, "Stage notes save failed");
    });
    if (!status) {
        return domain::Result<domain::StageNotes>::fail(status.error());
    }
    return domain::Result<domain::StageNotes>::ok(notes);
}

}  // namespace shekinah::storage
