#pragma once

#include <QImage>
#include <QString>

#include <filesystem>
#include <functional>
#include <string>

class QObject;

namespace shekinah::media {

[[nodiscard]] bool is_video_path(const std::filesystem::path& path);
[[nodiscard]] bool is_video_path(const QString& path);
[[nodiscard]] std::string video_thumbnail_cache_key(const std::filesystem::path& path);

void request_video_thumbnail(const std::filesystem::path& path,
                             const QObject* context,
                             std::function<void(QImage)> on_ready);

}  // namespace shekinah::media
