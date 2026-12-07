#include "shekinah/application/cue_presenter.hpp"

#include "cue_presenter_asset_resolution.hpp"

#include <utility>

namespace shekinah::application {

CuePresentationSet build_media_cue_presentation(
    const domain::MediaCue& media, const AssetPathResolver& resolve_asset_path) {
    CuePresentationSet result;
    result.title = media.title;

    std::filesystem::path background_path;
    if (const auto resolved = internal::resolve_asset_path(resolve_asset_path, media.asset);
        resolved.has_value()) {
        background_path = *resolved;
    }

    const auto cue = domain::MediaCue::cue_id();
    result.quick_cues.push_back(QuickCuePresentation{cue, 1, media.title, {}});
    result.cues.push_back(CuePresentation{
        cue,
        "Media",
        {},
        1,
        std::move(background_path),
        domain::FitMode::cover,
        {},
        std::nullopt,
        media.title,
        false,
    });
    return result;
}

}  // namespace shekinah::application
