#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

namespace shekinah::storage {

class StageTimerRepository {
public:
    virtual ~StageTimerRepository() = default;

    virtual domain::Result<domain::StageTimer> load_stage_timer() const = 0;
    virtual domain::Result<domain::StageTimer> save_stage_timer(
        const domain::StageTimer& timer) = 0;
};

}  // namespace shekinah::storage
