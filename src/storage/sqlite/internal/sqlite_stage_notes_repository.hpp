#pragma once

#include "shekinah/storage/project_store.hpp"
#include "shekinah/storage/stage_notes_repository.hpp"

namespace shekinah::storage {

class SqliteStageNotesRepository final : public StageNotesRepository {
public:
    explicit SqliteStageNotesRepository(ProjectStore& store) : store_(store) {}

    domain::Result<domain::StageNotes> load_stage_notes() const override;
    domain::Result<domain::StageNotes> save_stage_notes(
        const domain::StageNotes& notes) override;

private:
    ProjectStore& store_;
};

}  // namespace shekinah::storage
