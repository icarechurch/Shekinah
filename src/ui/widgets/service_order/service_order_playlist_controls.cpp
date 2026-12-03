#include "shekinah/ui/service_order_widget.hpp"

#include <QComboBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSize>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace shekinah::ui {

void ServiceOrderWidget::setup_playlist_controls(QVBoxLayout* layout) {
    auto* toolbar = new QWidget{this};
    toolbar->setObjectName(QStringLiteral("service-order-playlist-toolbar"));
    toolbar->setFixedHeight(36);
    auto* toolbar_layout = new QHBoxLayout{toolbar};
    toolbar_layout->setContentsMargins(8, 5, 8, 5);
    toolbar_layout->setSpacing(6);

    playlist_selector_ = new QComboBox{toolbar};
    playlist_selector_->setObjectName(QStringLiteral("playlist-selector"));
    playlist_selector_->setAccessibleName(QStringLiteral("Playlist"));
    playlist_selector_->setToolTip(QStringLiteral("Select Playlist"));
    playlist_selector_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    playlist_selector_->setMinimumWidth(0);
    toolbar_layout->addWidget(playlist_selector_, 1);

    const auto make_button = [toolbar](const QString& /*text*/,
                                       const QString& object_name,
                                       const QString& accessible_name,
                                       const QString& tooltip) {
        auto* button = new QPushButton{toolbar};
        button->setObjectName(object_name);
        button->setAccessibleName(accessible_name);
        button->setToolTip(tooltip);
        button->setProperty("playlistTool", true);
        button->setFixedSize(26, 26);
        button->setCursor(Qt::PointingHandCursor);
        button->setIconSize(QSize{14, 14});
        return button;
    };

    playlist_new_button_ = make_button(QStringLiteral("+"), QStringLiteral("playlist-new"),
                                       QStringLiteral("New Playlist"),
                                       QStringLiteral("New Playlist"));
    playlist_rename_button_ = make_button(QStringLiteral("✎"),
                                           QStringLiteral("playlist-rename"),
                                           QStringLiteral("Rename Playlist"),
                                           QStringLiteral("Rename Playlist"));
    playlist_delete_button_ = make_button(QStringLiteral("−"),
                                           QStringLiteral("playlist-delete"),
                                           QStringLiteral("Delete Playlist"),
                                           QStringLiteral("Delete Playlist"));
    toolbar_layout->addWidget(playlist_new_button_);
    toolbar_layout->addWidget(playlist_rename_button_);
    toolbar_layout->addWidget(playlist_delete_button_);

    QObject::connect(playlist_selector_,
                     qOverload<int>(&QComboBox::currentIndexChanged), this,
                     [this](int index) {
                         if (!playlist_selection_handler_ || index < 0 ||
                             index >= playlist_selector_->count()) {
                             return;
                         }
                         const auto value = playlist_selector_->itemData(index).toString().trimmed();
                         if (value.isEmpty()) {
                             return;
                         }
                         playlist_selection_handler_(domain::PlaylistId{value.toStdString()});
                     });
    QObject::connect(playlist_new_button_, &QPushButton::clicked, this,
                     [this] {
                         if (new_playlist_handler_) {
                             new_playlist_handler_();
                         }
                     });
    QObject::connect(playlist_rename_button_, &QPushButton::clicked, this,
                     [this] {
                         if (playlist_rename_handler_ && active_playlist_.has_value()) {
                             playlist_rename_handler_(*active_playlist_);
                         }
                     });
    QObject::connect(playlist_delete_button_, &QPushButton::clicked, this,
                     [this] {
                         if (playlist_delete_handler_ && active_playlist_.has_value()) {
                             playlist_delete_handler_(*active_playlist_);
                         }
                     });

    layout->addWidget(toolbar);
    update_playlist_controls_state();
}

}  // namespace shekinah::ui
