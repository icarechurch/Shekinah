#include "cue_presentation_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

#include <filesystem>
#include <optional>

namespace shekinah::ui {

CuePresentationCoordinator::CuePresentationCoordinator(storage::ProjectSession& session) noexcept
    : session_(session) {}

bool CuePresentationCoordinator::ready() const noexcept {
    return session_.is_open();
}

domain::Result<application::CuePresentationSet> CuePresentationCoordinator::load(
    const domain::ContentRef& content) const {
    if (!ready()) {
        return domain::Result<application::CuePresentationSet>::fail(
            {domain::ErrorCode::storage_failure, "Open a project before loading cues"});
    }

    const auto resolve_asset_path = [this](const domain::AssetId& asset_id)
        -> std::optional<std::filesystem::path> {
        const auto asset = session_.resolve_asset_path(asset_id);
        if (!asset) {
            return std::nullopt;
        }
        return *asset;
    };

    if (content.kind == domain::ContentKind::song) {
        const auto song = session_.load_song(std::get<domain::SongId>(content.id));
        if (!song) {
            return domain::Result<application::CuePresentationSet>::fail(song.error());
        }
        return domain::Result<application::CuePresentationSet>::ok(
            application::build_song_cue_presentation(*song, resolve_asset_path));
    }

    if (content.kind == domain::ContentKind::media) {
        const auto media = session_.load_media(std::get<domain::MediaId>(content.id));
        if (!media) {
            return domain::Result<application::CuePresentationSet>::fail(media.error());
        }
        return domain::Result<application::CuePresentationSet>::ok(
            application::build_media_cue_presentation(*media, resolve_asset_path));
    }

    const auto sermon = session_.load_sermon(std::get<domain::SermonId>(content.id));
    if (!sermon) {
        return domain::Result<application::CuePresentationSet>::fail(sermon.error());
    }
    return domain::Result<application::CuePresentationSet>::ok(
        application::build_sermon_cue_presentation(*sermon, resolve_asset_path));
}

}  // namespace shekinah::ui
