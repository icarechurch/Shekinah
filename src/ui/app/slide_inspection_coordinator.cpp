#include "slide_inspection_coordinator.hpp"

#include "content_persistence_coordinator.hpp"
#include "shekinah/storage/project_session.hpp"

#include <algorithm>
#include <utility>
#include <variant>

namespace shekinah::ui {
namespace {

domain::Status inspection_unavailable() {
    return domain::Status::fail(
        {domain::ErrorCode::storage_failure, "Slide inspection is unavailable"});
}

}  // namespace

SlideInspectionCoordinator::SlideInspectionCoordinator(
    storage::ProjectSession& session, ContentPersistenceCoordinator& persistence) noexcept
    : session_(session), persistence_(persistence) {}

std::optional<SlideInspection> SlideInspectionCoordinator::inspect(
    const domain::ContentRef& content, const domain::CueId& cue) const {
    if (!session_.is_open()) {
        return std::nullopt;
    }
    if (content.kind == domain::ContentKind::song) {
        const auto song = session_.load_song(std::get<domain::SongId>(content.id));
        if (!song) {
            return std::nullopt;
        }
        const auto slide = std::find_if(song->slides.begin(), song->slides.end(), [&](const auto& candidate) {
            return candidate.id == cue;
        });
        if (slide == song->slides.end()) {
            return std::nullopt;
        }
        const auto background = slide->background.has_value()
                                  ? slide->background
                                  : song->default_background;
        std::filesystem::path background_path;
        if (background.has_value()) {
            if (const auto resolved = session_.resolve_asset_path(background->asset); resolved) {
                background_path = *resolved;
            }
        }
        return SlideInspection{slide->id,
                               slide->section,
                               slide->lines,
                               background.has_value() ? background->fit : domain::FitMode::cover,
                               slide->lyrics_transition,
                               slide->text_style,
                               std::move(background_path)};
    }

    if (content.kind != domain::ContentKind::sermon) {
        return std::nullopt;
    }

    const auto sermon = session_.load_sermon(std::get<domain::SermonId>(content.id));
    if (!sermon) {
        return std::nullopt;
    }
    const auto slide = std::find_if(sermon->slides.begin(), sermon->slides.end(), [&](const auto& candidate) {
        return candidate.id == cue;
    });
    if (slide == sermon->slides.end()) {
        return std::nullopt;
    }
    std::filesystem::path background_path;
    if (const auto resolved = session_.resolve_asset_path(slide->image); resolved) {
        background_path = *resolved;
    }
    return SlideInspection{
        slide->id,
        "Sermon slide",
        {slide->image.value},
        domain::FitMode::cover,
        std::nullopt,
        {},
        std::move(background_path)};
}

domain::Status SlideInspectionCoordinator::save_song_slide(
    const domain::ContentRef& content,
    const domain::CueId& cue,
    std::string section,
    std::vector<std::string> lines,
    domain::FitMode fit,
    std::optional<domain::LyricsTransition> transition,
    domain::SlideTextStyle text_style) const {
    if (!session_.is_open() || content.kind != domain::ContentKind::song) {
        return inspection_unavailable();
    }
    auto song = session_.load_song(std::get<domain::SongId>(content.id));
    if (!song) {
        return inspection_unavailable();
    }
    const auto slide = std::find_if(song->slides.begin(), song->slides.end(), [&](const auto& candidate) {
        return candidate.id == cue;
    });
    if (slide == song->slides.end()) {
        return inspection_unavailable();
    }
    slide->section = std::move(section);
    slide->lines = std::move(lines);
    if (slide->background.has_value()) {
        slide->background->fit = fit;
    }
    slide->lyrics_transition = std::move(transition);
    slide->text_style = std::move(text_style);
    const auto saved = persistence_.save_song(*song);
    return saved ? domain::success() : domain::Status::fail(saved.error());
}

}  // namespace shekinah::ui
