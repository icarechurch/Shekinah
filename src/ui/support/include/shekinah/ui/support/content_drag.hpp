#pragma once

#include "shekinah/domain/model.hpp"

#include <QMimeData>
#include <QString>

#include <optional>

namespace shekinah::ui {

inline QString content_mime_type() {
    return QStringLiteral("application/x-shekinah-content-ref");
}

inline QMimeData* make_content_mime_data(const domain::ContentRef& content) {
    auto* data = new QMimeData;
    const char* prefix = "sermon:";
    std::string id;
    if (content.kind == domain::ContentKind::song) {
        prefix = "song:";
        id = std::get<domain::SongId>(content.id).value;
    } else if (content.kind == domain::ContentKind::sermon) {
        id = std::get<domain::SermonId>(content.id).value;
    } else {
        prefix = "media:";
        id = std::get<domain::MediaId>(content.id).value;
    }
    data->setData(content_mime_type(), QByteArray{prefix} + QByteArray::fromStdString(id));
    return data;
}

inline std::optional<domain::ContentRef> content_ref_from_mime_data(const QMimeData* data) {
    if (data == nullptr || !data->hasFormat(content_mime_type())) {
        return std::nullopt;
    }
    const auto value = data->data(content_mime_type());
    if (value.startsWith("song:")) {
        const auto id = value.sliced(5);
        return id.isEmpty() ? std::nullopt
                            : std::optional<domain::ContentRef>{domain::ContentRef::song(id.toStdString())};
    }
    if (value.startsWith("sermon:")) {
        const auto id = value.sliced(7);
        return id.isEmpty() ? std::nullopt
                            : std::optional<domain::ContentRef>{domain::ContentRef::sermon(id.toStdString())};
    }
    if (value.startsWith("media:")) {
        const auto id = value.sliced(6);
        return id.isEmpty() ? std::nullopt
                            : std::optional<domain::ContentRef>{domain::ContentRef::media(id.toStdString())};
    }
    return std::nullopt;
}

}  // namespace shekinah::ui
