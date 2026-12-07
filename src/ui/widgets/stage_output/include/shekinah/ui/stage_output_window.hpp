#pragma once

#include "shekinah/ui/stage_output_widget.hpp"

#include <QMainWindow>

#include <functional>

class QScreen;

namespace shekinah::ui {

class StageOutputWindow final : public QMainWindow {
public:
    explicit StageOutputWindow(QWidget* parent = nullptr);
    ~StageOutputWindow() override;

    void set_snapshot(application::StageOutputSnapshot snapshot);
    void set_notes(QString notes);
    void set_timer(domain::StageTimer timer);
    void set_timer_change_handler(std::function<void(domain::StageTimer)> handler);
    void show_fullscreen(QScreen* screen);
    void show_movable();

    [[nodiscard]] StageOutputWidget* stage_widget() const noexcept { return stage_widget_; }

private:
    StageOutputWidget* stage_widget_{nullptr};
};

}  // namespace shekinah::ui
