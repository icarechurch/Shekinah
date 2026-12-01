#pragma once

#include <QDialog>

#include <functional>
#include <optional>

class QLabel;
class QLineEdit;

namespace shekinah::ui {

class PlaylistNameDialog final : public QDialog {
public:
    using Validator = std::function<std::optional<QString>(QString)>;

    explicit PlaylistNameDialog(QWidget* parent = nullptr);

    void set_title(QString title);
    [[nodiscard]] QString title() const;
    void set_validator(Validator validator);

private:
    void accept_if_valid();
    void show_error(QString message);

    QLineEdit* title_{nullptr};
    QLabel* error_{nullptr};
    Validator validator_;
};

}  // namespace shekinah::ui
