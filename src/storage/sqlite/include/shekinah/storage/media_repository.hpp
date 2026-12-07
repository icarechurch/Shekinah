#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <vector>

namespace shekinah::storage {

class MediaRepository {
public:
    virtual ~MediaRepository() = default;

    virtual domain::Result<domain::MediaCue> save_media(const domain::MediaCue& media) = 0;
    virtual domain::Result<domain::MediaCue> load_media(const domain::MediaId& id) const = 0;
    virtual domain::Result<std::vector<domain::MediaCue>> list_media() const = 0;
};

}  // namespace shekinah::storage
