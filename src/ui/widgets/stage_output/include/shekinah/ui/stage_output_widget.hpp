#pragma once

#include "shekinah/application/stage_output.hpp"
#include "shekinah/ui/stage_timer_widget.hpp"

#include <QWidget>

#include <QString>

class QLabel;

namespace shekinah::ui {

class StageOutputWidget final : public QWidget {
public:
    explicit StageOutputWidget(QWidget* parent = nullptr);

    void set_snapshot(application::StageOutputSnapshot snapshot);
    void set_notes(QString notes);
    void set_timer(domain::StageTimer timer);
    void set_timer_change_handler(std::function<void(domain::StageTimer)> handler);

    [[nodiscard]] const application::StageOutputSnapshot& snapshot() const noexcept {
        return snapshot_;
    }
    [[nodiscard]] const QString& notes() const noexcept { return notes_; }
    [[nodiscard]] const domain::StageTimer& timer() const noexcept { return timer_->timer(); }
    [[nodiscard]] StageTimerWidget* timer_widget() const noexcept { return timer_; }

private:
    void refresh_labels();

    application::StageOutputSnapshot snapshot_{};
    QString notes_;
    QLabel* mode_label_{nullptr};
    QLabel* title_label_{nullptr};
    QLabel* section_label_{nullptr};
    QLabel* counter_label_{nullptr};
    QLabel* current_text_label_{nullptr};
    QLabel* next_label_{nullptr};
    QLabel* notes_label_{nullptr};
    StageTimerWidget* timer_{nullptr};
};

}  // namespace shekinah::ui
