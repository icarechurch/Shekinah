#include "internal/song_repository_writes.hpp"

#include "internal/sqlite_support.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>

namespace shekinah::storage::song_repository_internal {
namespace {

using sqlite_internal::Statement;
using sqlite_internal::bind_integer;
using sqlite_internal::bind_optional_integer;
using sqlite_internal::bind_optional_text;
using sqlite_internal::bind_text;
using sqlite_internal::sqlite_failure;
using sqlite_internal::step_done;

}  // namespace

domain::Status write_slides(sqlite3* database, const domain::Song& song) {
    Statement slide_insert{
        database,
        "INSERT INTO song_slides(id,song_id,ordinal,section_label,lines_json,background_asset_id,"
        "transition_type,transition_duration_ms,text_font_family,text_font_size_px,text_bold,"
        "text_italic,text_alignment) VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13);"};
    if (!slide_insert.ready()) {
        return sqlite_failure(database, "Could not prepare Song slide save");
    }
    for (std::size_t index = 0; index != song.slides.size(); ++index) {
        const auto& slide = song.slides[index];
        sqlite3_reset(slide_insert.get());
        sqlite3_clear_bindings(slide_insert.get());
        if (const auto bound = bind_text(slide_insert, 1, slide.id.value); !bound) {
            return bound;
        }
        if (const auto bound = bind_text(slide_insert, 2, song.id.value); !bound) {
            return bound;
        }
        if (const auto bound = bind_integer(slide_insert, 3, static_cast<std::int64_t>(index));
            !bound) {
            return bound;
        }
        if (const auto bound = bind_text(slide_insert, 4, slide.section); !bound) {
            return bound;
        }
        const auto lines_json = nlohmann::json(slide.lines).dump();
        if (const auto bound = bind_text(slide_insert, 5, lines_json); !bound) {
            return bound;
        }
        const std::optional<std::string> background = slide.background.has_value()
                                                          ? std::optional<std::string>{
                                                                slide.background->asset.value}
                                                          : std::nullopt;
        if (const auto bound = bind_optional_text(slide_insert, 6, background); !bound) {
            return bound;
        }
        const std::optional<std::int64_t> transition_type =
            slide.lyrics_transition.has_value()
                ? std::optional<std::int64_t>{static_cast<std::int64_t>(
                      slide.lyrics_transition->type)}
                : std::nullopt;
        const std::optional<std::int64_t> transition_duration =
            slide.lyrics_transition.has_value()
                ? std::optional<std::int64_t>{std::max(0, slide.lyrics_transition->duration_ms)}
                : std::nullopt;
        if (const auto bound = bind_optional_integer(slide_insert, 7, transition_type); !bound) {
            return bound;
        }
        if (const auto bound = bind_optional_integer(slide_insert, 8, transition_duration); !bound) {
            return bound;
        }
        if (const auto bound = bind_text(slide_insert, 9, slide.text_style.font_family); !bound) {
            return bound;
        }
        if (const auto bound = bind_integer(
                slide_insert, 10, std::max(0, slide.text_style.font_size_px));
            !bound) {
            return bound;
        }
        if (const auto bound = bind_integer(slide_insert, 11, slide.text_style.bold ? 1 : 0);
            !bound) {
            return bound;
        }
        if (const auto bound = bind_integer(slide_insert, 12, slide.text_style.italic ? 1 : 0);
            !bound) {
            return bound;
        }
        if (const auto bound = bind_integer(
                slide_insert, 13, static_cast<std::int64_t>(slide.text_style.alignment));
            !bound) {
            return bound;
        }
        if (const auto stepped = step_done(slide_insert, "Song slide save failed"); !stepped) {
            return stepped;
        }
    }
    return domain::success();
}

}  // namespace shekinah::storage::song_repository_internal
