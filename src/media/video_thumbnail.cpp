#include "shekinah/media/video_thumbnail.hpp"

#include "audience_output_shared_resources.hpp"

#include <QCoreApplication>
#include <QMediaPlayer>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoSink>

#include <algorithm>
#include <cctype>
#include <deque>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

namespace shekinah::media {
namespace {

bool is_video_extension(std::string extension) {
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return extension == ".mp4" || extension == ".mov" || extension == ".m4v" ||
           extension == ".webm" || extension == ".mkv" || extension == ".avi" ||
           extension == ".wmv";
}

class VideoThumbnailWorker final : public QObject {
public:
    explicit VideoThumbnailWorker(QObject* parent) : QObject(parent) {
        timeout_ = new QTimer{this};
        timeout_->setSingleShot(true);
        timeout_->setInterval(2500);
        QObject::connect(timeout_, &QTimer::timeout, this, [this] { finish_current({}); });
    }

    ~VideoThumbnailWorker() override {
        reset_player();
        waiters_.clear();
        queue_.clear();
    }

    void enqueue(const std::string& key,
                 const std::filesystem::path& path,
                 const QObject* context,
                 std::function<void(QImage)> callback) {
        if (context != nullptr && callback) {
            waiters_[key].push_back(Waiter{QPointer<const QObject>{context}, std::move(callback)});
        }
        if (active_key_ == key ||
            std::any_of(queue_.begin(), queue_.end(),
                        [&](const PendingItem& item) { return item.key == key; })) {
            return;
        }
        queue_.push_back(PendingItem{key, path});
        if (active_key_.empty()) {
            start_next();
        }
    }

private:
    struct Waiter {
        QPointer<const QObject> context;
        std::function<void(QImage)> callback;
    };

    struct PendingItem {
        std::string key;
        std::filesystem::path path;
    };

    void ensure_player() {
        if (player_ != nullptr) {
            return;
        }
        player_ = new QMediaPlayer{this};
        sink_ = new QVideoSink{this};
        player_->setVideoOutput(sink_);
        QObject::connect(sink_, &QVideoSink::videoFrameChanged, this,
                         [this](const QVideoFrame& frame) {
                             if (active_key_.empty() || !frame.isValid()) {
                                 return;
                             }
                             QImage image = frame.toImage();
                             if (image.isNull()) {
                                 return;
                             }
                             finish_current(image.scaled(
                                 320, 180, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                         });
        QObject::connect(player_, &QMediaPlayer::mediaStatusChanged, this,
                         [this](QMediaPlayer::MediaStatus status) {
                             if (active_key_.empty()) {
                                 return;
                             }
                             if (status == QMediaPlayer::InvalidMedia ||
                                 status == QMediaPlayer::EndOfMedia) {
                                 finish_current({});
                             }
                         });
        QObject::connect(player_, &QMediaPlayer::errorOccurred, this,
                         [this](QMediaPlayer::Error) {
                             if (!active_key_.empty()) {
                                 finish_current({});
                             }
                         });
    }

    void reset_player() {
        if (timeout_ != nullptr) {
            timeout_->stop();
        }
        if (player_ != nullptr) {
            player_->stop();
            player_->setSource(QUrl{});
            player_->deleteLater();
            player_ = nullptr;
        }
        if (sink_ != nullptr) {
            sink_->deleteLater();
            sink_ = nullptr;
        }
    }

    void start_next() {
        while (!queue_.empty()) {
            const auto item = std::move(queue_.front());
            queue_.pop_front();
            if (const auto cached = find_shared_slide_image(item.key); cached) {
                notify_waiters(item.key, *cached);
                continue;
            }
            if (!std::filesystem::is_regular_file(item.path)) {
                waiters_.erase(item.key);
                continue;
            }
            active_key_ = item.key;
            ensure_player();
            timeout_->start();
            player_->setSource(QUrl::fromLocalFile(QString::fromStdString(item.path.string())));
            player_->play();
            return;
        }
        reset_player();
    }

    void finish_current(QImage thumbnail) {
        if (active_key_.empty()) {
            return;
        }
        const std::string key = std::move(active_key_);
        active_key_.clear();
        timeout_->stop();
        if (player_ != nullptr) {
            player_->stop();
            player_->setSource(QUrl{});
        }
        if (!thumbnail.isNull()) {
            cache_shared_slide_image(key, thumbnail);
            notify_waiters(key, thumbnail);
        } else {
            waiters_.erase(key);
        }
        start_next();
    }

    void notify_waiters(const std::string& key, const QImage& thumbnail) {
        const auto it = waiters_.find(key);
        if (it == waiters_.end()) {
            return;
        }
        auto waiters = std::move(it->second);
        waiters_.erase(it);
        for (const auto& waiter : waiters) {
            if (waiter.context && waiter.callback) {
                waiter.callback(thumbnail);
            }
        }
    }

    QTimer* timeout_{nullptr};
    QMediaPlayer* player_{nullptr};
    QVideoSink* sink_{nullptr};
    std::string active_key_;
    std::deque<PendingItem> queue_;
    std::unordered_map<std::string, std::vector<Waiter>> waiters_;
};

VideoThumbnailWorker* shared_worker() {
    static QPointer<VideoThumbnailWorker> worker;
    auto* app = QCoreApplication::instance();
    if (app == nullptr) {
        return nullptr;
    }
    if (!worker) {
        worker = new VideoThumbnailWorker{app};
    }
    return worker;
}

}  // namespace

bool is_video_path(const std::filesystem::path& path) {
    return is_video_extension(path.extension().string());
}

bool is_video_path(const QString& path) {
    if (path.trimmed().isEmpty()) {
        return false;
    }
    return is_video_path(std::filesystem::path{path.toStdString()});
}

std::string video_thumbnail_cache_key(const std::filesystem::path& path) {
    return "vthumb|" + path.string();
}

void request_video_thumbnail(const std::filesystem::path& path,
                             const QObject* context,
                             std::function<void(QImage)> on_ready) {
    if (path.empty()) {
        return;
    }
    const auto key = video_thumbnail_cache_key(path);
    if (const auto cached = find_shared_slide_image(key); cached) {
        if (on_ready) {
            on_ready(*cached);
        }
        return;
    }
    if (auto* worker = shared_worker(); worker != nullptr) {
        worker->enqueue(key, path, context, std::move(on_ready));
    }
}

}  // namespace shekinah::media
