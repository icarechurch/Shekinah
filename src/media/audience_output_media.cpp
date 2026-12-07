#include "shekinah/media/audience_output.hpp"

#include "audience_video_output.hpp"
#include "audience_lyrics_overlay.hpp"
#include "shekinah/media/decoded_image_cache.hpp"

#include <QImageReader>

#include <utility>

namespace shekinah::media {
namespace {

DecodedImageCache& shared_slide_image_cache() {
    static DecodedImageCache cache{64ULL * 1024ULL * 1024ULL};
    return cache;
}

}  // namespace

void set_shared_slide_image_cache_limit(std::size_t byte_cap) noexcept {
    shared_slide_image_cache().set_byte_cap(byte_cap);
}

domain::Status AudienceOutput::load_slide_image(
    const std::filesystem::path& path, domain::FitMode background_fit) {
    if (!std::filesystem::is_regular_file(path)) {
        return domain::Status::fail({domain::ErrorCode::io_failure, "slide image path is not a file"});
    }
    const auto path_string = path.string();
    if (const auto cached = shared_slide_image_cache().find(path_string); cached) {
        slide_image_loaded_ = true;
        slide_background_path_ = QString::fromStdString(path_string);
        slide_background_image_ = *cached;
        slide_background_fit_ = background_fit;
        update_slide_renderer();
        update();
        return domain::success();
    }

    QImageReader reader{QString::fromStdString(path_string)};
    reader.setAutoTransform(true);
    const auto source_size = reader.size();
    if (source_size.isValid() && (source_size.width() > 1920 || source_size.height() > 1080)) {
        reader.setScaledSize(source_size.scaled(1920, 1080, Qt::KeepAspectRatio));
    }
    auto image = reader.read();
    if (image.isNull()) {
        return domain::Status::fail({domain::ErrorCode::io_failure, "unable to decode slide image"});
    }
    slide_image_loaded_ = true;
    slide_background_path_ = QString::fromStdString(path_string);
    shared_slide_image_cache().put(path_string, std::move(image));
    const auto cached = shared_slide_image_cache().find(path_string);
    slide_background_image_ = cached ? *cached : QImage{};
    slide_background_fit_ = background_fit;
    update_slide_renderer();
    update();
    return domain::success();
}

void AudienceOutput::clear_slide_image() noexcept {
    slide_image_loaded_ = false;
    slide_background_path_.clear();
    slide_background_image_ = {};
    update_slide_renderer();
    update();
}

domain::Status AudienceOutput::load_loop_video(const std::filesystem::path& path) {
    if (!std::filesystem::is_regular_file(path)) {
        return domain::Status::fail({domain::ErrorCode::io_failure, "loop-video path is not a file"});
    }
    const auto result = video_output_->load(
        path,
        program_.mode == domain::ProgramMode::cue && program_.show_background);
    if (result) {
        lyrics_overlay_->raise();
    }
    return result;
}

void AudienceOutput::clear_loop_video() {
    video_output_->clear();
}

}  // namespace shekinah::media
