#pragma once

#include "shekinah/application/song_reflow.hpp"
#include "shekinah/domain/result.hpp"

#include <QDialog>

class QListWidget;
class QComboBox;
class QLineEdit;
class QSpinBox;

namespace shekinah::ui {

class ReflowTextEdit;

class ReflowEditorDialog final : public QDialog {
public:
    explicit ReflowEditorDialog(QWidget* parent = nullptr);

    void set_text(std::string text);
    void set_reflow_document(application::SongReflowDocument document);
    void load_song(domain::SongId id);
    void set_title(QString title);
    void set_lyrics_transition(std::optional<domain::LyricsTransition> transition);
    domain::Status save_song() const;
    domain::Result<domain::Song> draft_song() const;
    [[nodiscard]] ReflowTextEdit* editor() const noexcept { return editor_; }
    [[nodiscard]] const application::SongReflowDocument& reflow_document() const noexcept;
    [[nodiscard]] int thumbnail_count() const noexcept;

private:
    void apply_theme();
    void refresh_thumbnails();

    domain::SongId song_id_;
    QLineEdit* title_{nullptr};
    QComboBox* lyrics_transition_{nullptr};
    QSpinBox* lyrics_transition_duration_{nullptr};
    ReflowTextEdit* editor_{nullptr};
    QListWidget* thumbnails_{nullptr};
};

}  // namespace shekinah::ui
