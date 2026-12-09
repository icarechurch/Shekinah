#include "shekinah/ui/main_window.hpp"

#include "audience_output_coordinator.hpp"
#include "operator_feature_services.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "program_status_coordinator.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"

#include <algorithm>
#include <utility>

namespace shekinah::ui {
namespace {

std::string remote_content_kind(const domain::ContentRef& content) {
    switch (content.kind) {
        case domain::ContentKind::song:
            return "song";
        case domain::ContentKind::sermon:
            return "sermon";
        case domain::ContentKind::media:
            return "media";
    }
    return "unknown";
}

std::string remote_content_id(const domain::ContentRef& content) {
    return std::visit([](const auto& id) { return id.value; }, content.id);
}

}  // namespace

void ShekinahWindow::update_program_status() {
    ++remote_revision_;
    auto projection = operator_services_->program_status().project();
    const auto program = projection.program;
    if (!program.live_cue.has_value()) {
        remote_live_cue_display_cache_.reset();
    } else if (const auto selected = presentation_.selected_item();
               selected.has_value() && selected->content == program.live_cue->content &&
               operator_page_ != nullptr && operator_page_->cue_grid() != nullptr) {
        RemoteLiveCueDisplayCache cache;
        cache.content_kind = remote_content_kind(program.live_cue->content);
        cache.content_id = remote_content_id(program.live_cue->content);
        for (const auto& cue : operator_page_->cue_grid()->cues()) {
            cache.cues.push_back({cue.id.value,
                                  (cue.footer_label.isEmpty() ? cue.section : cue.footer_label)
                                      .toStdString(),
                                  cue.summary.toStdString(),
                                  cue.number});
        }
        remote_live_cue_display_cache_ = std::move(cache);
    }
    operator_services_->page_projection().apply_program_status(std::move(projection));
    audience_output_services_->present(program);
    present_live_media();
}

}  // namespace shekinah::ui
