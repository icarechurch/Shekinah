#include "shekinah/ui/stage_output_widget.hpp"

#include <QFont>
#include <QLabel>
#include <QVBoxLayout>

namespace shekinah::ui {

StageOutputWidget::StageOutputWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("stage-output"));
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

    current_text_label_ = new QLabel{this};
    current_text_label_->setObjectName(QStringLiteral("stage-current-text"));
    current_text_label_->setWordWrap(true);
    current_text_label_->setMinimumHeight(180);
    QFont current_font = current_text_label_->font();
    current_font.setPointSize(28);
    current_text_label_->setFont(current_font);
    layout->addWidget(current_text_label_, 1);

    next_label_ = new QLabel{this};
    next_label_->setObjectName(QStringLiteral("stage-next"));
    next_label_->setWordWrap(true);
    layout->addWidget(next_label_);

    notes_label_ = new QLabel{this};
    notes_label_->setObjectName(QStringLiteral("stage-notes"));
    notes_label_->setWordWrap(true);
    layout->addWidget(notes_label_);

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

void StageOutputWidget::refresh_labels() {
    const auto mode = snapshot_.mode == domain::ProgramMode::cue
                          ? QStringLiteral("LIVE")
                          : snapshot_.mode == domain::ProgramMode::black ? QStringLiteral("BLACK")
                                                                          : QStringLiteral("STANDBY");
    mode_label_->setText(mode);
    title_label_->setText(QString::fromStdString(snapshot_.item_title));
    section_label_->setText(QString::fromStdString(snapshot_.section));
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
