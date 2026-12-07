#include "stage_output_coordinator.hpp"

#include "shekinah/ui/stage_output_window.hpp"

#include <utility>

namespace shekinah::ui {

StageOutputCoordinator::~StageOutputCoordinator() = default;

StageOutputWindow* StageOutputCoordinator::ensure() {
    if (!window_) {
        window_ = std::make_unique<StageOutputWindow>();
    }
    return window_.get();
}

StageOutputWindow* StageOutputCoordinator::current() const noexcept {
    return window_.get();
}

void StageOutputCoordinator::set_snapshot(application::StageOutputSnapshot snapshot) {
    ensure()->set_snapshot(std::move(snapshot));
}

void StageOutputCoordinator::set_notes(QString notes) {
    ensure()->set_notes(std::move(notes));
}

void StageOutputCoordinator::show_fullscreen(QScreen* screen) {
    ensure()->show_fullscreen(screen);
}

void StageOutputCoordinator::show_movable() {
    ensure()->show_movable();
}

void StageOutputCoordinator::hide() const {
    if (window_) {
        window_->hide();
    }
}

}  // namespace shekinah::ui
