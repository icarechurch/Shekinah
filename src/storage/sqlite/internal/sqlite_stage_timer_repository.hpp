#pragma once

#include "shekinah/storage/project_store.hpp"
#include "shekinah/storage/stage_timer_repository.hpp"

namespace shekinah::storage {

class SqliteStageTimerRepository final : public StageTimerRepository {
public:
    explicit SqliteStageTimerRepository(ProjectStore& store) : store_(store) {}

    domain::Result<domain::StageTimer> load_stage_timer() const override;
    domain::Result<domain::StageTimer> save_stage_timer(
        const domain::StageTimer& timer) override;

private:
    ProjectStore& store_;
};

}  // namespace shekinah::storage
