#include "sermon_import_coordinator.hpp"

#include "shekinah/storage/project_session.hpp"

#include <utility>

namespace shekinah::ui {

SermonImportCoordinator::SermonImportCoordinator(storage::ProjectSession& session) noexcept
    : session_(session) {}

domain::Result<domain::SermonDeck> SermonImportCoordinator::import_files(
    domain::SermonId id,
    std::string title,
    std::vector<std::filesystem::path> sources,
    bool preserve_order) const {
    return session_.import_sermon_files(
        std::move(id), std::move(title), std::move(sources), preserve_order);
}

}  // namespace shekinah::ui
