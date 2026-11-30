#include "shekinah/media/decoded_image_cache.hpp"

#include <utility>

namespace shekinah::media {

DecodedImageCache::DecodedImageCache(std::size_t byte_cap) : byte_cap_(byte_cap) {}

std::shared_ptr<const QImage> DecodedImageCache::find(const std::string& key) {
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        return {};
    }
    lru_.splice(lru_.end(), lru_, found->second.lru_position);
    found->second.lru_position = std::prev(lru_.end());
    return found->second.image;
}

void DecodedImageCache::put(std::string key, QImage image) {
    const std::size_t bytes = image.isNull() ? 0 : image.sizeInBytes();
    if (bytes == 0 || bytes > byte_cap_) {
        return;
    }

    if (const auto existing = entries_.find(key); existing != entries_.end()) {
        resident_bytes_ -= existing->second.bytes;
        lru_.erase(existing->second.lru_position);
        entries_.erase(existing);
    }

    lru_.push_back(key);
    entries_.emplace(
        std::move(key),
        Entry{std::make_shared<const QImage>(std::move(image)), bytes, std::prev(lru_.end())});
    resident_bytes_ += bytes;
    evict_until_fit();
}

void DecodedImageCache::set_byte_cap(std::size_t byte_cap) noexcept {
    byte_cap_ = byte_cap;
    evict_until_fit();
}

void DecodedImageCache::clear() noexcept {
    entries_.clear();
    lru_.clear();
    resident_bytes_ = 0;
}

void DecodedImageCache::evict_until_fit() {
    while (resident_bytes_ > byte_cap_ && !lru_.empty()) {
        const auto key = lru_.front();
        lru_.pop_front();
        const auto found = entries_.find(key);
        if (found != entries_.end()) {
            resident_bytes_ -= found->second.bytes;
            entries_.erase(found);
        }
    }
}

}  // namespace shekinah::media
