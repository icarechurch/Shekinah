#include "shekinah/ui/reflow_editor_dialog.hpp"

#include "shekinah/ui/reflow_text_edit.hpp"
#include "shekinah/ui/support/theme.hpp"

#include <QListWidget>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>

namespace shekinah::ui {

ReflowEditorDialog::ReflowEditorDialog(QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("reflow-editor-dialog"));
    setWindowTitle(QStringLiteral("Song Reflow"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 16);
    layout->setSpacing(10);
    auto* title_label = new QLabel{QStringLiteral("Song title"), this};
    title_label->setObjectName(QStringLiteral("song-title-label"));
    layout->addWidget(title_label);
    title_ = new QLineEdit{this};
    title_->setObjectName(QStringLiteral("song-title"));
    title_->setPlaceholderText(QStringLiteral("Song title"));
    title_label->setBuddy(title_);
    layout->addWidget(title_);

    auto* transition_label = new QLabel{QStringLiteral("Lyrics transition"), this};
    transition_label->setObjectName(QStringLiteral("song-lyrics-transition-label"));
    layout->addWidget(transition_label);
    lyrics_transition_ = new QComboBox{this};
    lyrics_transition_->setObjectName(QStringLiteral("song-lyrics-transition"));
    lyrics_transition_->addItem(QStringLiteral("Global default"));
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
    duration_label->setObjectName(QStringLiteral("song-lyrics-transition-duration-label"));
    layout->addWidget(duration_label);
    lyrics_transition_duration_ = new QSpinBox{this};
    lyrics_transition_duration_->setObjectName(QStringLiteral("song-lyrics-transition-duration"));
    lyrics_transition_duration_->setRange(0, 60000);
    lyrics_transition_duration_->setSingleStep(50);
    lyrics_transition_duration_->setSuffix(QStringLiteral(" ms"));
    duration_label->setBuddy(lyrics_transition_duration_);
    layout->addWidget(lyrics_transition_duration_);
    auto* splitter = new QSplitter{Qt::Horizontal, this};
    editor_ = new ReflowTextEdit{splitter};
    thumbnails_ = new QListWidget{splitter};
    thumbnails_->setObjectName(QStringLiteral("reflow-thumbnails"));
    splitter->addWidget(editor_);
    splitter->addWidget(thumbnails_);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);
    layout->addWidget(splitter);
    auto* actions = new QWidget{this};
    actions->setObjectName(QStringLiteral("song-editor-actions"));
    actions->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto* actions_layout = new QHBoxLayout{actions};
    actions_layout->setContentsMargins(0, 0, 0, 0);
    auto* split_button = new QPushButton{QStringLiteral("Split Slide / Reflow"), actions};
    split_button->setObjectName(QStringLiteral("split-slide-reflow"));
    split_button->setToolTip(QStringLiteral("Insert a slide break at the cursor (Ctrl+Enter)"));
    QObject::connect(split_button, &QPushButton::clicked, this, [this] {
        editor_->insert_slide_break();
    });
    actions_layout->addWidget(split_button);
    actions_layout->addStretch(1);

    auto* buttons = new QDialogButtonBox{
        QDialogButtonBox::Save | QDialogButtonBox::Cancel, actions};
    buttons->setObjectName(QStringLiteral("song-editor-buttons"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        if (save_song()) {
            accept();
        }
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    actions_layout->addWidget(buttons);
    layout->addWidget(actions);
    editor_->set_document_changed_handler([this] { refresh_thumbnails(); });
    resize(920, 600);

    apply_theme();
    QObject::connect(&ThemeManager::instance(), &ThemeManager::theme_changed, this,
                     [this](ThemeId) { apply_theme(); });
}

}  // namespace shekinah::ui
