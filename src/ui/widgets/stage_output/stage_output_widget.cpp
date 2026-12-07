#include "shekinah/ui/stage_output_widget.hpp"

#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace shekinah::ui {

StageOutputWidget::StageOutputWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("stage-output"));
    setStyleSheet(QStringLiteral(
        "QWidget#stage-output { background: #101318; color: #f3f4f6; }"
        "QLabel#stage-mode { color: #34d399; font-size: 12px; font-weight: 800; letter-spacing: 2px; }"
        "QLabel#stage-section { color: #a5b4fc; font-size: 16px; font-weight: 700; }"
        "QLabel#stage-counter { color: #9ca3af; font-size: 13px; }"
        "QFrame#stage-next-panel { background: #1b2029; border: 1px solid #374151; border-radius: 6px; }"
        "QLabel#stage-next { color: #d1d5db; font-size: 15px; }"
        "QWidget#stage-timer { color: #e5e7eb; }"
        "QLabel#stage-timer-display { color: #fbbf24; font-size: 20px; font-weight: 800; min-width: 64px; }"
        "QLabel#stage-notes { color: #fbbf24; font-size: 14px; }"));
    auto* layout = new QVBoxLayout{this};
    layout->setContentsMargins(32, 24, 32, 24);
    layout->setSpacing(10);

    mode_label_ = new QLabel{this};
    mode_label_->setObjectName(QStringLiteral("stage-mode"));
    layout->addWidget(mode_label_);

    title_label_ = new QLabel{this};
    title_label_->setObjectName(QStringLiteral("stage-title"));
    QFont title_font = title_label_->font();
    title_font.setPointSize(20);
    title_font.setBold(true);
    title_label_->setFont(title_font);
    layout->addWidget(title_label_);

    section_label_ = new QLabel{this};
    section_label_->setObjectName(QStringLiteral("stage-section"));
    layout->addWidget(section_label_);

    counter_label_ = new QLabel{this};
    counter_label_->setObjectName(QStringLiteral("stage-counter"));
    layout->addWidget(counter_label_);

    current_text_label_ = new QLabel{this};
    current_text_label_->setObjectName(QStringLiteral("stage-current-text"));
    current_text_label_->setWordWrap(true);
    current_text_label_->setMinimumHeight(180);
    QFont current_font = current_text_label_->font();
    current_font.setPointSize(28);
    current_text_label_->setFont(current_font);
    layout->addWidget(current_text_label_, 1);

    auto* next_panel = new QFrame{this};
    next_panel->setObjectName(QStringLiteral("stage-next-panel"));
    auto* next_layout = new QVBoxLayout{next_panel};
    next_layout->setContentsMargins(12, 8, 12, 8);
    next_label_ = new QLabel{next_panel};
    next_label_->setObjectName(QStringLiteral("stage-next"));
    next_label_->setWordWrap(true);
    next_layout->addWidget(next_label_);
    layout->addWidget(next_panel);

    notes_label_ = new QLabel{this};
    notes_label_->setObjectName(QStringLiteral("stage-notes"));
    notes_label_->setWordWrap(true);
    layout->addWidget(notes_label_);

    timer_ = new StageTimerWidget{this};
    layout->addWidget(timer_);

    refresh_labels();
}

void StageOutputWidget::set_snapshot(application::StageOutputSnapshot snapshot) {
    snapshot_ = std::move(snapshot);
    refresh_labels();
}

void StageOutputWidget::set_notes(QString notes) {
    notes_ = std::move(notes);
    refresh_labels();
}

void StageOutputWidget::set_timer(domain::StageTimer timer) {
    timer_->set_timer(timer);
}

void StageOutputWidget::set_timer_change_handler(
    std::function<void(domain::StageTimer)> handler) {
    timer_->set_change_handler(std::move(handler));
}

void StageOutputWidget::refresh_labels() {
    const auto mode = snapshot_.mode == domain::ProgramMode::cue
                          ? QStringLiteral("LIVE")
                          : snapshot_.mode == domain::ProgramMode::black ? QStringLiteral("BLACK")
                                                                          : QStringLiteral("STANDBY");
    mode_label_->setText(mode);
    title_label_->setText(QString::fromStdString(snapshot_.item_title));
    section_label_->setText(QString::fromStdString(snapshot_.section));
    counter_label_->setText(snapshot_.total_slides > 0
                                ? QStringLiteral("Slide %1 / %2")
                                      .arg(snapshot_.slide_index)
                                      .arg(snapshot_.total_slides)
                                : QStringLiteral("No active slide"));
    current_text_label_->setText(QString::fromStdString(snapshot_.current_text));

    const QString next = snapshot_.next_summary.empty() && snapshot_.next_section.empty()
                             ? QStringLiteral("Next: End of current item")
                             : QStringLiteral("Next: %1\n%2")
                                   .arg(QString::fromStdString(snapshot_.next_section),
                                        QString::fromStdString(snapshot_.next_summary));
    next_label_->setText(next);
    notes_label_->setText(notes_.isEmpty() ? QStringLiteral("Notes: —")
                                           : QStringLiteral("Notes: %1").arg(notes_));
}

}  // namespace shekinah::ui
