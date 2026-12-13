#include "shekinah/ui/library_dock_widget.hpp"

#include "library_components.hpp"
#include "shekinah/media/video_thumbnail.hpp"

#include <QIcon>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>

#include <filesystem>
#include <utility>

namespace shekinah::ui {
using namespace library_internal;

void LibraryDockWidget::set_asset_root(std::filesystem::path root) {
    if (asset_root_ != root) {
        thumbnail_cache_.clear();
    }
    asset_root_ = std::move(root);
}

void LibraryDockWidget::add_asset(domain::AssetRecord asset) {
    const auto filename = std::filesystem::path{asset.relative_path}.filename().string();
    auto* item = new QListWidgetItem{
        QString::fromStdString(filename.empty() ? asset.relative_path : filename)};
    item->setData(kContentIdRole, QString::fromStdString(asset.id.value));
    item->setData(kAssetKindRole, static_cast<int>(asset.kind));
    item->setData(kAssetSizeRole, static_cast<qulonglong>(asset.size_bytes));
    item->setData(kRelativePathRole, QString::fromStdString(asset.relative_path));
    item->setToolTip(QStringLiteral("%1\n%2 (%3 bytes)\nDrag onto a Song or Slide to set background")
                         .arg(QString::fromStdString(asset.relative_path))
                         .arg(format_compact_bytes(asset.size_bytes))
                         .arg(static_cast<qulonglong>(asset.size_bytes)));
    if (asset.kind == domain::AssetKind::image && !asset_root_.empty()) {
        const QIcon thumbnail = load_bounded_thumbnail(asset);
        if (!thumbnail.isNull()) {
            item->setIcon(thumbnail);
        }
    } else if (asset.kind == domain::AssetKind::video) {
        item->setIcon(shared_video_icon_);
        if (!asset_root_.empty()) {
            const QString asset_id = QString::fromStdString(asset.id.value);
            media::request_video_thumbnail(
                asset_root_ / asset.relative_path,
                this,
                [this, asset_id](QImage image) {
                    if (assets_ == nullptr || image.isNull()) {
                        return;
                    }
                    const QImage scaled = image.scaled(
                        kThumbnailWidth,
                        kThumbnailHeight,
                        Qt::KeepAspectRatio,
                        Qt::SmoothTransformation);
                    const QPixmap pixmap = QPixmap::fromImage(scaled);
                    if (pixmap.isNull()) {
                        return;
                    }
                    const QIcon icon{pixmap};
                    for (int index = 0; index != assets_->count(); ++index) {
                        auto* entry = assets_->item(index);
                        if (entry != nullptr &&
                            entry->data(kContentIdRole).toString() == asset_id) {
                            entry->setIcon(icon);
                            break;
                        }
                    }
                });
        }
    }
    assets_->addItem(item);
    apply_filter_to_asset(item, search_->text());
    update_tab_and_header_state();
    update_empty_state();
}

std::optional<domain::AssetId> LibraryDockWidget::selected_asset_id() const {
    if (assets_ == nullptr || assets_->currentItem() == nullptr) {
        return std::nullopt;
    }
    const auto id = assets_->currentItem()->data(kContentIdRole).toString();
    return id.isEmpty() ? std::nullopt
                        : std::optional<domain::AssetId>{domain::AssetId{id.toStdString()}};
}

}  // namespace shekinah::ui
