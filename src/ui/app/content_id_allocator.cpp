#include "content_id_allocator.hpp"

#include "shekinah/storage/project_session.hpp"

#include <string>

namespace shekinah::ui {

ContentIdAllocator::ContentIdAllocator(storage::ProjectSession& session) noexcept
    : session_(session) {}

domain::SongId ContentIdAllocator::allocate_song_id() {
    for (;;) {
        const auto candidate = "song-" + std::to_string(next_content_id_++);
        if (!session_.is_open() || !session_.load_song(domain::SongId{candidate})) {
            return domain::SongId{candidate};
        }
    }
}

domain::SermonId ContentIdAllocator::allocate_sermon_id() {
    for (;;) {
        const auto candidate = "sermon-" + std::to_string(next_content_id_++);
        if (!session_.is_open() || !session_.load_sermon(domain::SermonId{candidate})) {
            return domain::SermonId{candidate};
        }
    }
}

domain::MediaId ContentIdAllocator::allocate_media_id() {
    for (;;) {
        const auto candidate = "media-" + std::to_string(next_content_id_++);
        if (!session_.is_open() || !session_.load_media(domain::MediaId{candidate})) {
            return domain::MediaId{candidate};
        }
    }
}

void ContentIdAllocator::reset() noexcept {
    next_content_id_ = 1;
}

}  // namespace shekinah::ui
