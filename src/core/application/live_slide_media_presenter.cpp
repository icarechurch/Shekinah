#include "shekinah/application/live_slide_presenter.hpp"

namespace shekinah::application {

LiveSlidePresentation build_live_media_presentation(
    const domain::MediaCue& media, const domain::CueId& cue) {
    LiveSlidePresentation result;
    result.item_title = media.title;
    result.total_slides = 1;
    if (cue != domain::MediaCue::cue_id()) {
        return result;
    }

    result.slide_index = 1;
    result.section = "Media";
    result.background_asset = media.asset;
    return result;
}

}  // namespace shekinah::application
