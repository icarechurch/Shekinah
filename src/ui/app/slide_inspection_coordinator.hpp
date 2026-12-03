#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace shekinah::storage {
class ProjectSession;
}

namespace shekinah::ui {
class ContentPersistenceCoordinator;

struct SlideInspection final {
    domain::CueId cue;
    std::string section;
    std::vector<std::string> lines;
    domain::FitMode fit{domain::FitMode::cover};
    std::optional<domain::LyricsTransition> lyrics_transition;
    domain::SlideTextStyle text_style;
    std::filesystem::path background_path;
};

class SlideInspectionCoordinator final {
public:
    SlideInspectionCoordinator(storage::ProjectSession& session,
                               ContentPersistenceCoordinator& persistence) noexcept;

    [[nodiscard]] std::optional<SlideInspection> inspect(const domain::ContentRef& content,
                                                         const domain::CueId& cue) const;
    [[nodiscard]] domain::Status save_song_slide(const domain::ContentRef& content,
                                                 const domain::CueId& cue,
                                                 std::string section,
                                                 std::vector<std::string> lines,
                                                 domain::FitMode fit,
                                                 std::optional<domain::LyricsTransition> transition,
                                                 domain::SlideTextStyle text_style) const;

private:
    storage::ProjectSession& session_;
    ContentPersistenceCoordinator& persistence_;
};

}  // namespace shekinah::ui
