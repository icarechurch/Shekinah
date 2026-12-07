#include "shekinah/ui/library_dock_widget.hpp"

#include "library_components.hpp"

#include <QAction>
#include <QListWidget>
#include <QMenu>

namespace shekinah::ui {
using namespace library_internal;

void LibraryDockWidget::setup_media_interactions() {
    media_->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(media_, &QListWidget::customContextMenuRequested, this,
                     [this](const QPoint& position) {
                         auto* item = media_->itemAt(position);
                         if (item == nullptr || !add_content_handler_) {
                             return;
                         }
                         QMenu menu{this};
                         auto* add = menu.addAction(QStringLiteral("Add to Service Order"));
                         QObject::connect(add, &QAction::triggered, this, [this, item] {
                             if (add_content_handler_) {
                                 add_content_handler_(domain::ContentRef::media(
                                     item->data(kContentIdRole).toString().toStdString()));
                             }
                         });
                         menu.exec(media_->viewport()->mapToGlobal(position));
                     });
    QObject::connect(media_, &QListWidget::itemDoubleClicked, this,
                     [this](QListWidgetItem* item) {
                         if (item != nullptr && add_content_handler_) {
                             add_content_handler_(domain::ContentRef::media(
                                 item->data(kContentIdRole).toString().toStdString()));
                         }
                     });
}

}  // namespace shekinah::ui
