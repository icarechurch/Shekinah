#include "shekinah/ui/inspector_dialog.hpp"

#include "shekinah/media/slide_renderer.hpp"
#include "shekinah/ui/support/theme.hpp"

#include <QComboBox>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFrame>
#include <QFontComboBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QFont>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <utility>

namespace shekinah::ui {
namespace {

class InspectorSlidePreview final : public QFrame {
public:
    explicit InspectorSlidePreview(QWidget* parent) : QFrame(parent) {
        setAttribute(Qt::WA_OpaquePaintEvent);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        setMinimumHeight(120);
    }

    [[nodiscard]] bool hasHeightForWidth() const override { return true; }

    [[nodiscard]] int heightForWidth(int width) const override {
        return std::clamp(static_cast<int>(std::lround(static_cast<double>(width) * 9.0 / 16.0)),
                          120,
                          240);
    }

    void set_content(QString text,
                     QString background_path,
                     domain::FitMode background_fit,
                     domain::SlideTextStyle text_style) {
        text_ = std::move(text);
        background_path_ = std::move(background_path);
        background_fit_ = background_fit;
        renderer_.set_content(media::SlideRenderData{
            text_,
            background_path_,
            background_fit_,
            true,
            true,
            media::SlideTextMode::preview,
            {},
            std::move(text_style),
        });
        setProperty("slide-text", text_);
        setProperty("slide-background-path", background_path_);
        setProperty("slide-background-fit", static_cast<int>(background_fit_));
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        const auto& palette = ThemeManager::instance().palette();
        QPainter painter{this};
        painter.setRenderHint(QPainter::Antialiasing, true);

        const bool has_content = !text_.trimmed().isEmpty() || !background_path_.trimmed().isEmpty();
        if (has_content) {
            renderer_.paint(painter, rect());
        } else {
            painter.fillRect(rect(), palette.preview_well_bg);
            painter.setPen(palette.preview_well_text);
            QFont font = painter.font();
            font.setPixelSize(10);
            font.setBold(true);
            font.setLetterSpacing(QFont::AbsoluteSpacing, 1.8);
            painter.setFont(font);
            painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("EDIT PREVIEW"));
        }

        painter.setPen(QPen{palette.accent, 1.5});
        painter.drawRect(rect().adjusted(1, 1, -1, -1));
    }

private:
    QString text_;
    QString background_path_;
    domain::FitMode background_fit_{domain::FitMode::cover};
    media::SlideRenderer renderer_;
};

domain::FitMode fit_from_index(int index) {
    return index == 0 ? domain::FitMode::contain
                      : index == 1 ? domain::FitMode::cover : domain::FitMode::stretch;
}

}  // namespace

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

    auto* preview_label = new QLabel{QStringLiteral("Draft preview (not live until saved)"), this};
    preview_label->setObjectName(QStringLiteral("inspector-preview-label"));
    layout->addWidget(preview_label);
    preview_ = new InspectorSlidePreview{this};
    preview_->setObjectName(QStringLiteral("inspector-slide-preview"));
    layout->addWidget(preview_);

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

    auto* font_label = new QLabel{QStringLiteral("Font"), this};
    font_label->setObjectName(QStringLiteral("inspector-font-family-label"));
    layout->addWidget(font_label);
    font_family_ = new QFontComboBox{this};
    font_family_->setObjectName(QStringLiteral("inspector-font-family"));
    font_label->setBuddy(font_family_);
    layout->addWidget(font_family_);

    auto* font_size_label = new QLabel{QStringLiteral("Font size"), this};
    font_size_label->setObjectName(QStringLiteral("inspector-font-size-label"));
    layout->addWidget(font_size_label);
    font_size_ = new QSpinBox{this};
    font_size_->setObjectName(QStringLiteral("inspector-font-size"));
    font_size_->setRange(0, 240);
    font_size_->setSpecialValueText(QStringLiteral("Auto (fit)"));
    font_size_->setSuffix(QStringLiteral(" px"));
    font_size_label->setBuddy(font_size_);
    layout->addWidget(font_size_);

    auto* style_options = new QWidget{this};
    style_options->setObjectName(QStringLiteral("inspector-text-style-options"));
    auto* style_options_layout = new QHBoxLayout{style_options};
    style_options_layout->setContentsMargins(0, 0, 0, 0);
    bold_ = new QCheckBox{QStringLiteral("Bold"), style_options};
    bold_->setObjectName(QStringLiteral("inspector-bold"));
    italic_ = new QCheckBox{QStringLiteral("Italic"), style_options};
    italic_->setObjectName(QStringLiteral("inspector-italic"));
    style_options_layout->addWidget(bold_);
    style_options_layout->addWidget(italic_);
    style_options_layout->addStretch(1);
    layout->addWidget(style_options);

    auto* alignment_label = new QLabel{QStringLiteral("Text alignment"), this};
    alignment_label->setObjectName(QStringLiteral("inspector-text-alignment-label"));
    layout->addWidget(alignment_label);
    alignment_ = new QComboBox{this};
    alignment_->setObjectName(QStringLiteral("inspector-text-alignment"));
    alignment_->addItem(QStringLiteral("Left"));
    alignment_->addItem(QStringLiteral("Center"));
    alignment_->addItem(QStringLiteral("Right"));
    alignment_label->setBuddy(alignment_);
    layout->addWidget(alignment_);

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

    QObject::connect(lyrics_, &QPlainTextEdit::textChanged, this,
                     [this] { refresh_preview(); });
    QObject::connect(fit_mode_, qOverload<int>(&QComboBox::currentIndexChanged), this,
                     [this](int) { refresh_preview(); });
    QObject::connect(font_family_, &QFontComboBox::currentFontChanged, this,
                     [this](const QFont&) { refresh_preview(); });
    QObject::connect(font_size_, qOverload<int>(&QSpinBox::valueChanged), this,
                     [this](int) { refresh_preview(); });
    QObject::connect(bold_, &QCheckBox::toggled, this,
                     [this](bool) { refresh_preview(); });
    QObject::connect(italic_, &QCheckBox::toggled, this,
                     [this](bool) { refresh_preview(); });
    QObject::connect(alignment_, qOverload<int>(&QComboBox::currentIndexChanged), this,
                     [this](int) { refresh_preview(); });

    auto* buttons = new QDialogButtonBox{QDialogButtonBox::Save | QDialogButtonBox::Close, this};
    buttons->setObjectName(QStringLiteral("inspector-buttons"));
    save_button_ = buttons->button(QDialogButtonBox::Save);
    save_button_->setObjectName(QStringLiteral("inspector-save"));
    QObject::connect(save_button_, &QPushButton::clicked, this,
                     [this] { emit_save(); });
    QObject::connect(buttons->button(QDialogButtonBox::Close), &QPushButton::clicked, this,
                     &QDialog::hide);
    layout->addWidget(buttons);
    resize(420, 600);

    apply_theme();
    QObject::connect(&ThemeManager::instance(), &ThemeManager::theme_changed, this,
                     [this](ThemeId) { apply_theme(); });
}

void InspectorDialog::refresh_preview() {
    if (preview_ == nullptr) {
        return;
    }
    static_cast<InspectorSlidePreview*>(preview_)->set_content(
        lyrics_->toPlainText(),
        background_path_,
        fit_from_index(fit_mode_->currentIndex()),
        text_style());
}

domain::SlideTextStyle InspectorDialog::text_style() const {
    return domain::SlideTextStyle{
        font_family_->currentFont().family().toStdString(),
        font_size_->value(),
        bold_->isChecked(),
        italic_->isChecked(),
        alignment_->currentIndex() == 0
            ? domain::SlideTextAlignment::left
            : alignment_->currentIndex() == 2 ? domain::SlideTextAlignment::right
                                               : domain::SlideTextAlignment::center,
    };
}

void InspectorDialog::set_text_style(domain::SlideTextStyle style) {
    font_family_->setCurrentFont(style.font_family.empty()
                                      ? QGuiApplication::font()
                                      : QFont{QString::fromStdString(style.font_family)});
    font_size_->setValue(std::clamp(style.font_size_px, 0, 240));
    bold_->setChecked(style.bold);
    italic_->setChecked(style.italic);
    alignment_->setCurrentIndex(style.alignment == domain::SlideTextAlignment::left
                                    ? 0
                                    : style.alignment == domain::SlideTextAlignment::right ? 2 : 1);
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
            !supported ? (content_.kind == domain::ContentKind::media
                              ? QStringLiteral("Media cues are read-only in Inspector.")
                              : QStringLiteral("Sermon slides are read-only in Inspector."))
                       : QStringLiteral("Saving is unavailable for this Inspector."));
    }
}

void InspectorDialog::show_inspector(domain::ContentRef content, domain::CueId cue) {
    content_ = std::move(content);
    cue_ = std::move(cue);
    background_path_.clear();
    section_->clear();
    lyrics_->clear();
    set_text_style({});
    fit_mode_->setCurrentIndex(1);
    lyrics_transition_->setCurrentIndex(0);
    lyrics_transition_duration_->setValue(0);
    refresh_preview();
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
                                 std::optional<domain::LyricsTransition> transition,
                                 std::filesystem::path background_path,
                                 domain::SlideTextStyle text_style) {
    content_ = std::move(content);
    cue_ = std::move(cue);
    background_path_ = QString::fromStdString(background_path.string());
    section_->setText(QString::fromStdString(section));
    QString lyrics;
    for (std::size_t index = 0; index != lines.size(); ++index) {
        if (index != 0) {
            lyrics += QLatin1Char('\n');
        }
        lyrics += QString::fromStdString(lines[index]);
    }
    lyrics_->setPlainText(lyrics);
    set_text_style(std::move(text_style));
    fit_mode_->setCurrentIndex(fit == domain::FitMode::contain ? 0 : fit == domain::FitMode::cover ? 1 : 2);
    if (transition.has_value()) {
        lyrics_transition_->setCurrentIndex(static_cast<int>(transition->type) + 1);
        lyrics_transition_duration_->setValue(std::max(0, transition->duration_ms));
    } else {
        lyrics_transition_->setCurrentIndex(0);
        lyrics_transition_duration_->setValue(0);
    }
    refresh_preview();
    refresh_save_validation();
    setWindowTitle(QStringLiteral("Inspector — %1").arg(QString::fromStdString(cue_.value)));
    show();
    raise();
    activateWindow();
}

}  // namespace shekinah::ui
