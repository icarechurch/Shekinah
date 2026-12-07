#include "stage_output_coordinator.hpp"

#include "shekinah/ui/stage_output_window.hpp"

#include <utility>

namespace shekinah::ui {

StageOutputCoordinator::StageOutputCoordinator() = default;

StageOutputCoordinator::~StageOutputCoordinator() = default;

StageOutputWindow* StageOutputCoordinator::ensure() {
    if (!window_) {
        window_ = std::make_unique<StageOutputWindow>();
        if (snapshot_.has_value()) {
            window_->set_snapshot(*snapshot_);
        }
        window_->set_notes(notes_);
        if (timer_.has_value()) {
            window_->set_timer(*timer_);
        }
        window_->set_timer_change_handler(timer_change_handler_);
    }
    return window_.get();
}

StageOutputWindow* StageOutputCoordinator::current() const noexcept {
    return window_.get();
}

void StageOutputCoordinator::set_snapshot(application::StageOutputSnapshot snapshot) {
    snapshot_ = snapshot;
    ensure()->set_snapshot(std::move(snapshot));
}

void StageOutputCoordinator::present(application::StageOutputSnapshot snapshot) {
    snapshot_ = snapshot;
    if (window_) {
        window_->set_snapshot(std::move(snapshot));
    }
}

void StageOutputCoordinator::set_notes(QString notes) {
    notes_ = notes;
    ensure()->set_notes(std::move(notes));
}

void StageOutputCoordinator::present_notes(QString notes) {
    notes_ = notes;
    if (window_) {
        window_->set_notes(std::move(notes));
    }
}

void StageOutputCoordinator::set_timer(domain::StageTimer timer) {
    timer_ = timer;
    ensure()->set_timer(timer);
}

void StageOutputCoordinator::present_timer(domain::StageTimer timer) {
    timer_ = timer;
    if (window_) {
        window_->set_timer(timer);
    }
}

void StageOutputCoordinator::set_timer_change_handler(
    std::function<void(domain::StageTimer)> handler) {
    timer_change_handler_ = std::move(handler);
    if (window_) {
        window_->set_timer_change_handler(timer_change_handler_);
    }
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
