#pragma once

#include <QImage>

#include <cstddef>
#include <memory>
#include <string>

namespace shekinah::media {

[[nodiscard]] std::shared_ptr<const QImage> find_shared_slide_image(const std::string& key);
void cache_shared_slide_image(std::string key, QImage image);
void set_shared_slide_image_cache_limit(std::size_t byte_cap) noexcept;

}  // namespace shekinah::media
