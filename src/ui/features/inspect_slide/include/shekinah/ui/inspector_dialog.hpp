#pragma once

#include "shekinah/domain/model.hpp"

#include <QDialog>

#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <vector>

class QComboBox;
class QCheckBox;
class QFontComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace shekinah::ui {

class InspectorDialog final : public QDialog {
public:
    using SaveHandler = std::function<void(domain::CueId,
                                           std::string,
                                           std::vector<std::string>,
                                           domain::FitMode,
                                           std::optional<domain::LyricsTransition>,
                                           domain::SlideTextStyle)>;

    explicit InspectorDialog(QWidget* parent = nullptr);

    void show_inspector(domain::ContentRef content, domain::CueId cue);
    void show_slide(domain::ContentRef content,
                    domain::CueId cue,
                    std::string section,
                    std::vector<std::string> lines,
                    domain::FitMode fit,
                    std::optional<domain::LyricsTransition> transition = {},
                    std::filesystem::path background_path = {},
                    domain::SlideTextStyle text_style = {});
    void set_save_handler(SaveHandler handler);
    [[nodiscard]] const domain::ContentRef& requested_content() const noexcept { return content_; }
    [[nodiscard]] const domain::CueId& requested_cue() const noexcept { return cue_; }

private:
    void apply_theme();
    void emit_save();
    void refresh_preview();
    void refresh_save_validation();
    void set_text_style(domain::SlideTextStyle style);
    [[nodiscard]] domain::SlideTextStyle text_style() const;

    domain::ContentRef content_{domain::ContentRef::song("selected")};
    domain::CueId cue_;
    QString background_path_;
    QLabel* validation_{nullptr};
    QWidget* preview_{nullptr};
    QLineEdit* section_{nullptr};
    QPlainTextEdit* lyrics_{nullptr};
    QFontComboBox* font_family_{nullptr};
    QSpinBox* font_size_{nullptr};
    QCheckBox* bold_{nullptr};
    QCheckBox* italic_{nullptr};
    QComboBox* alignment_{nullptr};
    QComboBox* fit_mode_{nullptr};
    QComboBox* lyrics_transition_{nullptr};
    QSpinBox* lyrics_transition_duration_{nullptr};
    QPushButton* save_button_{nullptr};
    SaveHandler save_handler_;
};

}  // namespace shekinah::ui
