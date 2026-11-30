#pragma once

#include <QImage>

#include <cstddef>
#include <list>
#include <map>
#include <memory>
#include <string>

namespace shekinah::media {

class DecodedImageCache final {
public:
    explicit DecodedImageCache(std::size_t byte_cap);

    [[nodiscard]] std::shared_ptr<const QImage> find(const std::string& key);
    void put(std::string key, QImage image);
    void set_byte_cap(std::size_t byte_cap) noexcept;
    void clear() noexcept;

    [[nodiscard]] std::size_t resident_bytes() const noexcept { return resident_bytes_; }
    [[nodiscard]] std::size_t entry_count() const noexcept { return entries_.size(); }

private:
    struct Entry {
        std::shared_ptr<const QImage> image;
        std::size_t bytes{0};
        std::list<std::string>::iterator lru_position;
    };

    void evict_until_fit();

    std::size_t byte_cap_{0};
    std::size_t resident_bytes_{0};
    std::list<std::string> lru_;
    std::map<std::string, Entry> entries_;
};

}  // namespace shekinah::media
