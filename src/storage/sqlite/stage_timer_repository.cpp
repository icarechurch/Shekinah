#include "internal/sqlite_stage_timer_repository.hpp"

#include "internal/sqlite_support.hpp"

#include <sstream>

namespace shekinah::storage {
namespace {

using sqlite_internal::Statement;
using sqlite_internal::bind_text;
using sqlite_internal::sqlite_failure;
using sqlite_internal::step_done;

constexpr char kStageTimerKey[] = "stage.timer";
constexpr std::int64_t kMaximumTimerSeconds = 24 * 60 * 60;

bool valid_timer(const domain::StageTimer& timer) {
    return timer.total_seconds >= 0 && timer.total_seconds <= kMaximumTimerSeconds &&
           timer.elapsed_seconds >= 0 && timer.elapsed_seconds <= timer.total_seconds;
}

}  // namespace

domain::Result<domain::StageTimer> SqliteStageTimerRepository::load_stage_timer() const {
    Statement statement{store_.native_handle(), "SELECT value FROM settings WHERE key=?1 LIMIT 1;"};
    if (!statement.ready()) {
        return domain::Result<domain::StageTimer>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare stage timer load"});
    }
    if (const auto bound = bind_text(statement, 1, kStageTimerKey); !bound) {
        return domain::Result<domain::StageTimer>::fail(bound.error());
    }
    if (sqlite3_step(statement.get()) != SQLITE_ROW) {
        return domain::Result<domain::StageTimer>::ok(domain::StageTimer{});
    }
    const auto* raw_value = sqlite3_column_text(statement.get(), 0);
    if (raw_value == nullptr) {
        return domain::Result<domain::StageTimer>::fail(
            {domain::ErrorCode::storage_failure, "Stage timer value is NULL"});
    }

    std::istringstream encoded{reinterpret_cast<const char*>(raw_value)};
    domain::StageTimer timer;
    int running = 0;
    char separator = 0;
    if (!(encoded >> timer.total_seconds >> separator) || separator != '|'
        || !(encoded >> timer.elapsed_seconds >> separator) || separator != '|'
        || !(encoded >> running) || (running != 0 && running != 1)) {
        return domain::Result<domain::StageTimer>::fail(
            {domain::ErrorCode::storage_failure, "Stage timer value is malformed"});
    }
    encoded >> std::ws;
    if (!encoded.eof() || !valid_timer(timer)) {
        return domain::Result<domain::StageTimer>::fail(
            {domain::ErrorCode::storage_failure, "Stage timer value is invalid"});
    }
    timer.running = running != 0;
    return domain::Result<domain::StageTimer>::ok(timer);
}

domain::Result<domain::StageTimer> SqliteStageTimerRepository::save_stage_timer(
    const domain::StageTimer& timer) {
    if (!valid_timer(timer)) {
        return domain::Result<domain::StageTimer>::fail(
            {domain::ErrorCode::invalid_input, "Stage timer values are outside the supported range"});
    }
    std::ostringstream encoded;
    encoded << timer.total_seconds << '|' << timer.elapsed_seconds << '|'
            << (timer.running ? 1 : 0);
    const auto value = encoded.str();

    const auto status = store_.transaction([&](sqlite3* database) {
        Statement statement{database,
                            "INSERT INTO settings(key,value) VALUES(?1,?2) "
                            "ON CONFLICT(key) DO UPDATE SET value=excluded.value;"};
        if (!statement.ready()) {
            return sqlite_failure(database, "Could not prepare stage timer save");
        }
        if (const auto bound = bind_text(statement, 1, kStageTimerKey); !bound) {
            return bound;
        }
        if (const auto bound = bind_text(statement, 2, value); !bound) {
            return bound;
        }
        return step_done(statement, "Stage timer save failed");
    });
    if (!status) {
        return domain::Result<domain::StageTimer>::fail(status.error());
    }
    return domain::Result<domain::StageTimer>::ok(timer);
}

}  // namespace shekinah::storage
