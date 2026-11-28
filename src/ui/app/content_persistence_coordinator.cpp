#include "content_persistence_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

ContentPersistenceCoordinator::ContentPersistenceCoordinator(
    storage::ProjectSession& session, application::PresentationService& presentation) noexcept
    : session_(session), presentation_(presentation) {}

domain::Result<domain::Song> ContentPersistenceCoordinator::save_song(const domain::Song& song) {
    const auto saved = session_.save_song(song);
    if (saved) {
        presentation_.register_song(*saved);
    }
    return saved;
}

domain::Result<domain::SermonDeck> ContentPersistenceCoordinator::save_sermon(
    const domain::SermonDeck& sermon) {
    const auto saved = session_.save_sermon(sermon);
    if (saved) {
        presentation_.register_sermon(*saved);
    }
    return saved;
}

}  // namespace shekinah::ui
