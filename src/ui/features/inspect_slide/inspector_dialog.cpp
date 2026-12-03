#include "shekinah/ui/inspector_dialog.hpp"

#include "shekinah/ui/support/theme.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>

namespace shekinah::ui {

InspectorDialog::InspectorDialog(QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("inspector-dialog"));
    setWindowFlag(Qt::Tool, true);
    setModal(false);
    setWindowTitle(QStringLiteral("Inspector"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 16);
    layout->setSpacing(10);
    auto* description = new QLabel{
        QStringLiteral("Edit this cue without changing the live Program."), this};
    description->setObjectName(QStringLiteral("inspector-description"));
    description->setWordWrap(true);
    layout->addWidget(description);

    validation_ = new QLabel{this};
    validation_->setObjectName(QStringLiteral("inspector-validation"));
    validation_->setWordWrap(true);
    validation_->setVisible(false);
    layout->addWidget(validation_);

    auto* section_label = new QLabel{QStringLiteral("Section"), this};
    section_label->setObjectName(QStringLiteral("inspector-section-label"));
    layout->addWidget(section_label);
    section_ = new QLineEdit{this};
    section_->setObjectName(QStringLiteral("inspector-section"));
    section_->setPlaceholderText(QStringLiteral("Section label"));
    section_label->setBuddy(section_);
    layout->addWidget(section_);

    auto* lyrics_label = new QLabel{QStringLiteral("Slide text"), this};
    lyrics_label->setObjectName(QStringLiteral("inspector-lyrics-label"));
    layout->addWidget(lyrics_label);
    lyrics_ = new QPlainTextEdit{this};
    lyrics_->setObjectName(QStringLiteral("inspector-lyrics"));
    lyrics_->setPlaceholderText(QStringLiteral("Slide lyrics"));
    lyrics_label->setBuddy(lyrics_);
    layout->addWidget(lyrics_, 1);

    auto* fit_label = new QLabel{QStringLiteral("Background fit"), this};
    fit_label->setObjectName(QStringLiteral("inspector-fit-mode-label"));
    layout->addWidget(fit_label);
    fit_mode_ = new QComboBox{this};
    fit_mode_->setObjectName(QStringLiteral("inspector-fit-mode"));
    fit_mode_->addItem(QStringLiteral("Contain"));
    fit_mode_->addItem(QStringLiteral("Cover"));
    fit_mode_->addItem(QStringLiteral("Stretch"));
    fit_label->setBuddy(fit_mode_);
    layout->addWidget(fit_mode_);

    auto* transition_label = new QLabel{QStringLiteral("Lyrics transition"), this};
    transition_label->setObjectName(QStringLiteral("inspector-lyrics-transition-label"));
    layout->addWidget(transition_label);
    lyrics_transition_ = new QComboBox{this};
    lyrics_transition_->setObjectName(QStringLiteral("inspector-lyrics-transition"));
    lyrics_transition_->addItem(QStringLiteral("Song default"));
    lyrics_transition_->addItem(QStringLiteral("Instant cut"));
    lyrics_transition_->addItem(QStringLiteral("Fade"));
    lyrics_transition_->addItem(QStringLiteral("Crossfade"));
    lyrics_transition_->addItem(QStringLiteral("Slide left"));
    lyrics_transition_->addItem(QStringLiteral("Slide right"));
    lyrics_transition_->addItem(QStringLiteral("Slide up"));
    lyrics_transition_->addItem(QStringLiteral("Slide down"));
    lyrics_transition_->addItem(QStringLiteral("Scale in"));
    lyrics_transition_->addItem(QStringLiteral("Scale out"));
    transition_label->setBuddy(lyrics_transition_);
    layout->addWidget(lyrics_transition_);

    auto* duration_label = new QLabel{QStringLiteral("Transition duration"), this};
    duration_label->setObjectName(QStringLiteral("inspector-lyrics-transition-duration-label"));
    layout->addWidget(duration_label);
    lyrics_transition_duration_ = new QSpinBox{this};
    lyrics_transition_duration_->setObjectName(
        QStringLiteral("inspector-lyrics-transition-duration"));
    lyrics_transition_duration_->setRange(0, 60000);
    lyrics_transition_duration_->setSingleStep(50);
    lyrics_transition_duration_->setSuffix(QStringLiteral(" ms"));
    duration_label->setBuddy(lyrics_transition_duration_);
    layout->addWidget(lyrics_transition_duration_);

    auto* buttons = new QDialogButtonBox{QDialogButtonBox::Save | QDialogButtonBox::Close, this};
    buttons->setObjectName(QStringLiteral("inspector-buttons"));
    save_button_ = buttons->button(QDialogButtonBox::Save);
    save_button_->setObjectName(QStringLiteral("inspector-save"));
    QObject::connect(save_button_, &QPushButton::clicked, this,
                     [this] { emit_save(); });
    QObject::connect(buttons->button(QDialogButtonBox::Close), &QPushButton::clicked, this,
                     &QDialog::hide);
    layout->addWidget(buttons);
    resize(420, 360);

    apply_theme();
    QObject::connect(&ThemeManager::instance(), &ThemeManager::theme_changed, this,
                     [this](ThemeId) { apply_theme(); });
}

void InspectorDialog::set_save_handler(SaveHandler handler) {
    save_handler_ = std::move(handler);
    refresh_save_validation();
}

void InspectorDialog::refresh_save_validation() {
    const bool supported = content_.kind == domain::ContentKind::song;
    const bool available = supported && !cue_.empty() && static_cast<bool>(save_handler_);
    save_button_->setEnabled(available);
    validation_->setVisible(!available);
    if (!available) {
        validation_->setText(
            !supported ? QStringLiteral("Sermon slides are read-only in Inspector.")
                       : QStringLiteral("Saving is unavailable for this Inspector."));
    }
}

void InspectorDialog::show_inspector(domain::ContentRef content, domain::CueId cue) {
    content_ = std::move(content);
    cue_ = std::move(cue);
    section_->clear();
    lyrics_->clear();
    fit_mode_->setCurrentIndex(1);
    lyrics_transition_->setCurrentIndex(0);
    lyrics_transition_duration_->setValue(0);
    refresh_save_validation();
    setWindowTitle(QStringLiteral("Inspector — %1").arg(QString::fromStdString(cue_.value)));
    show();
    raise();
    activateWindow();
}

void InspectorDialog::show_slide(domain::ContentRef content,
                                 domain::CueId cue,
                                 std::string section,
                                 std::vector<std::string> lines,
                                 domain::FitMode fit,
                                 std::optional<domain::LyricsTransition> transition) {
    content_ = std::move(content);
    cue_ = std::move(cue);
    section_->setText(QString::fromStdString(section));
    QString lyrics;
    for (std::size_t index = 0; index != lines.size(); ++index) {
        if (index != 0) {
            lyrics += QLatin1Char('\n');
        }
        lyrics += QString::fromStdString(lines[index]);
    }
    lyrics_->setPlainText(lyrics);
    fit_mode_->setCurrentIndex(fit == domain::FitMode::contain ? 0 : fit == domain::FitMode::cover ? 1 : 2);
    if (transition.has_value()) {
        lyrics_transition_->setCurrentIndex(static_cast<int>(transition->type) + 1);
        lyrics_transition_duration_->setValue(std::max(0, transition->duration_ms));
    } else {
        lyrics_transition_->setCurrentIndex(0);
        lyrics_transition_duration_->setValue(0);
    }
    refresh_save_validation();
    setWindowTitle(QStringLiteral("Inspector — %1").arg(QString::fromStdString(cue_.value)));
    show();
    raise();
    activateWindow();
}

}  // namespace shekinah::ui
