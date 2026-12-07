#pragma once

#include "shekinah/storage/media_repository.hpp"
#include "shekinah/storage/project_store.hpp"

namespace shekinah::storage {

class SqliteMediaRepository final : public MediaRepository {
public:
    explicit SqliteMediaRepository(ProjectStore& store) : store_(store) {}

    domain::Result<domain::MediaCue> save_media(const domain::MediaCue& media) override;
    domain::Result<domain::MediaCue> load_media(const domain::MediaId& id) const override;
    domain::Result<std::vector<domain::MediaCue>> list_media() const override;

private:
    ProjectStore& store_;
};

}  // namespace shekinah::storage
