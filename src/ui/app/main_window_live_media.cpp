#include "main_window_live_media.hpp"

#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui::main_window_internal {

LiveMediaCoordinator::LiveMediaCoordinator(storage::ProjectSession& session) noexcept
    : session_(session) {}

bool LiveMediaCoordinator::ready() const noexcept {
    return session_.is_open();
}

std::optional<LiveMediaSnapshot> LiveMediaCoordinator::resolve(
    const domain::ProgramState& program) const {
    if (program.mode != domain::ProgramMode::cue || !program.live_cue.has_value()) {
        return std::nullopt;
    }

    const auto& cue = *program.live_cue;
    LiveMediaSnapshot snapshot;
    if (cue.content.kind == domain::ContentKind::song) {
        const auto song = session_.load_song(std::get<domain::SongId>(cue.content.id));
        if (song) {
            snapshot.presentation = application::build_live_song_presentation(*song, cue.cue);
        }
    } else {
        const auto deck = session_.load_sermon(std::get<domain::SermonId>(cue.content.id));
        if (deck) {
            snapshot.presentation = application::build_live_sermon_presentation(*deck, cue.cue);
        }
    }

    if (snapshot.presentation.background_asset.has_value()) {
        const auto asset = session_.load_asset(*snapshot.presentation.background_asset);
        if (asset) {
            snapshot.asset = *asset;
            const auto asset_path =
                session_.resolve_asset_path(*snapshot.presentation.background_asset);
            if (asset_path) {
                snapshot.asset_path = *asset_path;
            }
        }
    }
    return snapshot;
}

}  // namespace shekinah::ui::main_window_internal
