#include "shekinah/ui/inspector_dialog.hpp"

#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>

#include <algorithm>
#include <utility>

namespace shekinah::ui {

void InspectorDialog::emit_save() {
    if (!save_handler_ || cue_.empty() || content_.kind != domain::ContentKind::song) {
        return;
    }

    std::vector<std::string> lines;
    const auto values = lyrics_->toPlainText().split(QLatin1Char('\n'), Qt::KeepEmptyParts);
    lines.reserve(static_cast<std::size_t>(values.size()));
    for (const auto& value : values) {
        lines.push_back(value.toStdString());
    }
    const auto fit = fit_mode_->currentIndex() == 0
                         ? domain::FitMode::contain
                         : fit_mode_->currentIndex() == 1 ? domain::FitMode::cover : domain::FitMode::stretch;
    std::optional<domain::LyricsTransition> transition;
    if (lyrics_transition_->currentIndex() > 0) {
        transition = domain::LyricsTransition{
            static_cast<domain::LyricsTransitionType>(lyrics_transition_->currentIndex() - 1),
            std::max(0, lyrics_transition_duration_->value()),
        };
    }
    save_handler_(cue_,
                  section_->text().trimmed().toStdString(),
                  std::move(lines),
                  fit,
                  transition,
                  text_style());
    hide();
}

}  // namespace shekinah::ui
