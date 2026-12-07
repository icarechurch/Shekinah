#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

namespace shekinah::storage {

class StageNotesRepository {
public:
    virtual ~StageNotesRepository() = default;

    virtual domain::Result<domain::StageNotes> load_stage_notes() const = 0;
    virtual domain::Result<domain::StageNotes> save_stage_notes(
        const domain::StageNotes& notes) = 0;
};

}  // namespace shekinah::storage
