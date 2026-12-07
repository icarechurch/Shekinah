#pragma once

#include "shekinah/application/stage_output.hpp"

#include <QWidget>

#include <QString>

class QLabel;

namespace shekinah::ui {

class StageOutputWidget final : public QWidget {
public:
    explicit StageOutputWidget(QWidget* parent = nullptr);

    void set_snapshot(application::StageOutputSnapshot snapshot);
    void set_notes(QString notes);

    [[nodiscard]] const application::StageOutputSnapshot& snapshot() const noexcept {
        return snapshot_;
    }
    [[nodiscard]] const QString& notes() const noexcept { return notes_; }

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
};

}  // namespace shekinah::ui
