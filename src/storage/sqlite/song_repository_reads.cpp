#include "internal/sqlite_song_repository.hpp"

#include "internal/sqlite_support.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <string>
#include <optional>
#include <utility>
#include <vector>

namespace shekinah::storage {
namespace {

using sqlite_internal::Statement;
using sqlite_internal::bind_text;

std::optional<domain::LyricsTransition> read_transition(
    sqlite3_stmt* statement, int type_index, int duration_index) {
    if (sqlite3_column_type(statement, type_index) == SQLITE_NULL) {
        return std::nullopt;
    }
    const auto raw_type = sqlite3_column_int(statement, type_index);
    constexpr int transition_count = 9;
    if (raw_type < 0 || raw_type >= transition_count) {
        return std::nullopt;
    }
    const auto raw_duration = sqlite3_column_type(statement, duration_index) == SQLITE_NULL
                                  ? 0
                                  : sqlite3_column_int(statement, duration_index);
    return domain::LyricsTransition{
        static_cast<domain::LyricsTransitionType>(raw_type), std::max(0, raw_duration)};
}

domain::SlideTextAlignment read_alignment(sqlite3_stmt* statement, int index) {
    const auto raw_alignment = sqlite3_column_int(statement, index);
    switch (raw_alignment) {
    case 0:
        return domain::SlideTextAlignment::left;
    case 2:
        return domain::SlideTextAlignment::right;
    default:
        return domain::SlideTextAlignment::center;
    }
}

}  // namespace

domain::Result<domain::Song> SqliteSongRepository::load_song(const domain::SongId& id) const {
    Statement song_statement{store_.native_handle(),
                             "SELECT title,default_background_asset_id,default_transition_type,"
                             "default_transition_duration_ms FROM songs "
                             "WHERE id=?1 AND archived=0 LIMIT 1;"};
    if (!song_statement.ready()) {
        return domain::Result<domain::Song>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare Song load"});
    }
    if (const auto bound = bind_text(song_statement, 1, id.value); !bound) {
        return domain::Result<domain::Song>::fail(bound.error());
    }
    if (sqlite3_step(song_statement.get()) != SQLITE_ROW) {
        return domain::Result<domain::Song>::fail(
            {domain::ErrorCode::not_found, "Song was not found"});
    }
    const auto* raw_title = sqlite3_column_text(song_statement.get(), 0);
    if (raw_title == nullptr) {
        return domain::Result<domain::Song>::fail(
            {domain::ErrorCode::storage_failure, "Song title is NULL"});
    }
    std::optional<domain::BackgroundRef> default_background;
    const auto* raw_background = sqlite3_column_text(song_statement.get(), 1);
    if (raw_background != nullptr) {
        default_background = domain::BackgroundRef{
            domain::AssetId{reinterpret_cast<const char*>(raw_background)}, domain::FitMode::cover};
    }
    const auto default_transition = read_transition(song_statement.get(), 2, 3);

    Statement slide_statement{store_.native_handle(),
                              "SELECT id,section_label,lines_json,background_asset_id,transition_type,"
                              "transition_duration_ms,text_font_family,text_font_size_px,text_bold,"
                              "text_italic,text_alignment FROM song_slides "
                              "WHERE song_id=?1 ORDER BY ordinal ASC;"};
    if (!slide_statement.ready()) {
        return domain::Result<domain::Song>::fail(
            {domain::ErrorCode::storage_failure, "Could not prepare Song slide load"});
    }
    if (const auto bound = bind_text(slide_statement, 1, id.value); !bound) {
        return domain::Result<domain::Song>::fail(bound.error());
    }

    std::vector<domain::Slide> slides;
    int result = SQLITE_ROW;
    while ((result = sqlite3_step(slide_statement.get())) == SQLITE_ROW) {
        const auto* raw_id = sqlite3_column_text(slide_statement.get(), 0);
        const auto* raw_section = sqlite3_column_text(slide_statement.get(), 1);
        const auto* raw_lines = sqlite3_column_text(slide_statement.get(), 2);
        if (raw_id == nullptr || raw_section == nullptr || raw_lines == nullptr) {
            return domain::Result<domain::Song>::fail(
                {domain::ErrorCode::storage_failure, "Song slide contains NULL text"});
        }
        std::vector<std::string> lines;
        try {
            lines = nlohmann::json::parse(reinterpret_cast<const char*>(raw_lines))
                        .get<std::vector<std::string>>();
        } catch (const nlohmann::json::exception&) {
            return domain::Result<domain::Song>::fail(
                {domain::ErrorCode::storage_failure, "Song slide lines contain invalid JSON"});
        }
        std::optional<domain::BackgroundRef> background;
        const auto* raw_slide_background = sqlite3_column_text(slide_statement.get(), 3);
        if (raw_slide_background != nullptr) {
            background = domain::BackgroundRef{
                domain::AssetId{reinterpret_cast<const char*>(raw_slide_background)},
                domain::FitMode::cover,
            };
        }
        const auto transition = read_transition(slide_statement.get(), 4, 5);
        const auto* raw_font_family = sqlite3_column_text(slide_statement.get(), 6);
        domain::SlideTextStyle text_style;
        if (raw_font_family != nullptr) {
            text_style.font_family = reinterpret_cast<const char*>(raw_font_family);
        }
        text_style.font_size_px = std::max(0, sqlite3_column_int(slide_statement.get(), 7));
        text_style.bold = sqlite3_column_int(slide_statement.get(), 8) != 0;
        text_style.italic = sqlite3_column_int(slide_statement.get(), 9) != 0;
        text_style.alignment = read_alignment(slide_statement.get(), 10);
        slides.push_back(domain::Slide{
            domain::CueId{reinterpret_cast<const char*>(raw_id)},
            reinterpret_cast<const char*>(raw_section),
            std::move(lines),
            background,
            transition,
            std::move(text_style),
        });
    }
    if (result != SQLITE_DONE) {
        return domain::Result<domain::Song>::fail(
            {domain::ErrorCode::storage_failure, "Could not iterate Song slides"});
    }
    return domain::Result<domain::Song>::ok(domain::Song{
        id,
        reinterpret_cast<const char*>(raw_title),
        default_background,
        std::move(slides),
        default_transition,
    });
}

}  // namespace shekinah::storage
