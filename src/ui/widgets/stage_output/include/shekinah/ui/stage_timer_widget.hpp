#pragma once

#include "shekinah/domain/model.hpp"

#include <QWidget>

#include <functional>

class QLabel;
class QPushButton;
class QSpinBox;
class QTimer;

namespace shekinah::ui {

class StageTimerWidget final : public QWidget {
public:
    explicit StageTimerWidget(QWidget* parent = nullptr);

    void set_timer(domain::StageTimer timer);
    void set_change_handler(std::function<void(domain::StageTimer)> handler);
    void start_pause();
    void reset();

    [[nodiscard]] const domain::StageTimer& timer() const noexcept { return timer_; }

private:
    void advance();
    void refresh();
    void changed();

    domain::StageTimer timer_{};
    std::function<void(domain::StageTimer)> change_handler_;
    QLabel* display_label_{nullptr};
    QSpinBox* duration_spin_{nullptr};
    QPushButton* start_pause_button_{nullptr};
    QPushButton* reset_button_{nullptr};
    QTimer* ticker_{nullptr};
};

}  // namespace shekinah::ui
