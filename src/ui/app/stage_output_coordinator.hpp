#pragma once

#include "shekinah/application/stage_output.hpp"

#include <QString>

#include <functional>
#include <memory>
#include <optional>

class QScreen;

namespace shekinah::ui {

class StageOutputWindow;

class StageOutputCoordinator final {
public:
    StageOutputCoordinator();
    ~StageOutputCoordinator();

    StageOutputCoordinator(const StageOutputCoordinator&) = delete;
    StageOutputCoordinator& operator=(const StageOutputCoordinator&) = delete;

    StageOutputWindow* ensure();
    StageOutputWindow* current() const noexcept;
    void set_snapshot(application::StageOutputSnapshot snapshot);
    void present(application::StageOutputSnapshot snapshot);
    void set_notes(QString notes);
    void present_notes(QString notes);
    void set_timer(domain::StageTimer timer);
    void present_timer(domain::StageTimer timer);
    void set_timer_change_handler(std::function<void(domain::StageTimer)> handler);
    void show_fullscreen(QScreen* screen);
    void show_movable();
    void hide() const;

private:
    std::optional<application::StageOutputSnapshot> snapshot_;
    QString notes_;
    std::optional<domain::StageTimer> timer_;
    std::function<void(domain::StageTimer)> timer_change_handler_;
    std::unique_ptr<StageOutputWindow> window_;
};

}  // namespace shekinah::ui
