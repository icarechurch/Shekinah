#include "shekinah/storage/content_repository.hpp"

#include "internal/sqlite_media_repository.hpp"

namespace shekinah::storage {

domain::Result<domain::MediaCue> SqliteContentRepository::save_media(
    const domain::MediaCue& media) {
    return media_->save_media(media);
}

domain::Result<domain::MediaCue> SqliteContentRepository::load_media(
    const domain::MediaId& id) const {
    return media_->load_media(id);
}

domain::Result<std::vector<domain::MediaCue>> SqliteContentRepository::list_media() const {
    return media_->list_media();
}

}  // namespace shekinah::storage
