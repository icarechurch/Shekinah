#include "shekinah/ui/playlist_name_dialog.hpp"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace shekinah::ui {

PlaylistNameDialog::PlaylistNameDialog(QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("playlist-name-dialog"));
    setWindowTitle(QStringLiteral("Playlist Name"));
    setModal(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 16);
    layout->setSpacing(10);
    auto* description = new QLabel{
        QStringLiteral("Give this playlist a name so it is easy to find during a service."), this};
    description->setWordWrap(true);
    layout->addWidget(description);

    title_ = new QLineEdit{this};
    title_->setObjectName(QStringLiteral("playlist-name"));
    title_->setPlaceholderText(QStringLiteral("Playlist name"));
    title_->setClearButtonEnabled(true);
    title_->setAccessibleName(QStringLiteral("Playlist name"));
    layout->addWidget(title_);

    error_ = new QLabel{this};
    error_->setObjectName(QStringLiteral("playlist-name-error"));
    error_->setWordWrap(true);
    error_->setStyleSheet(QStringLiteral("color: #d64545;"));
    error_->setVisible(false);
    layout->addWidget(error_);

    auto* buttons = new QDialogButtonBox{QDialogButtonBox::Save | QDialogButtonBox::Cancel, this};
    buttons->setObjectName(QStringLiteral("playlist-name-buttons"));
    buttons->button(QDialogButtonBox::Save)->setDefault(true);
    QObject::connect(buttons->button(QDialogButtonBox::Save), &QPushButton::clicked, this,
                     [this] { accept_if_valid(); });
    QObject::connect(buttons->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this,
                     &QDialog::reject);
    layout->addWidget(buttons);

    setMinimumWidth(360);
    setFocusProxy(title_);
    QTimer::singleShot(0, title_, [this] {
        title_->setFocus(Qt::OtherFocusReason);
        title_->selectAll();
    });
}

void PlaylistNameDialog::set_title(QString title) {
    title_->setText(std::move(title));
    title_->selectAll();
}

QString PlaylistNameDialog::title() const {
    return title_->text().trimmed();
}

void PlaylistNameDialog::set_validator(Validator validator) {
    validator_ = std::move(validator);
}

void PlaylistNameDialog::accept_if_valid() {
    const auto value = title();
    if (value.isEmpty()) {
        show_error(QStringLiteral("A playlist name is required."));
        return;
    }

    if (validator_) {
        if (const auto error = validator_(value); error.has_value()) {
            show_error(*error);
            return;
        }
    }

    error_->clear();
    error_->setVisible(false);
    accept();
}

void PlaylistNameDialog::show_error(QString message) {
    error_->setText(std::move(message));
    error_->setVisible(true);
    title_->setFocus(Qt::OtherFocusReason);
    title_->selectAll();
}

}  // namespace shekinah::ui
