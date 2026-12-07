#include "library_catalog_coordinator.hpp"

#include "asset_catalog_coordinator.hpp"
#include "shekinah/storage/project_session.hpp"
#include "shekinah/ui/library_dock_widget.hpp"

namespace shekinah::ui {

LibraryCatalogCoordinator::LibraryCatalogCoordinator(
    storage::ProjectSession& session, AssetCatalogCoordinator& assets) noexcept
    : session_(session), assets_(assets) {}

void LibraryCatalogCoordinator::refresh(LibraryDockWidget& library) {
    library.clear_contents();

    if (!session_.is_open() || !assets_.available()) {
        return;
    }

    library.set_asset_root(session_.root());
    const auto asset_records = assets_.list();
    if (asset_records) {
        for (const auto& asset : *asset_records) {
            library.add_asset(asset);
        }
    }

    const auto song_records = session_.list_songs();
    if (song_records) {
        for (const auto& song : *song_records) {
            library.add_song(song);
        }
    }

    const auto sermon_records = session_.list_sermons();
    if (sermon_records) {
        for (const auto& sermon : *sermon_records) {
            library.add_sermon(sermon);
        }
    }

    const auto media_records = session_.list_media();
    if (media_records) {
        for (const auto& media : *media_records) {
            library.add_media(media);
        }
    }

}

}  // namespace shekinah::ui
