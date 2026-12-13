#include "cue_card.hpp"

#include "shekinah/media/video_thumbnail.hpp"
#include "shekinah/ui/support/theme.hpp"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QSizePolicy>

#include <algorithm>
#include <cmath>

namespace shekinah::ui {

CueGridWidget::CueCard::CueCard(const CueView& cue, std::size_t index, CueGridWidget& owner)
    : QWidget(&owner), cue_(cue), index_(index), owner_(owner) {
    setObjectName(QStringLiteral("cue-%1").arg(QString::fromStdString(cue.id.value)));
    setMinimumSize(120, 100);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);
    setAcceptDrops(true);
    setProperty("cue-section", cue.section);
    setProperty("cue-summary", cue.summary);
    setProperty("cue-number", cue.number);
    setProperty(
        "cue-footer-label",
        cue.footer_label.isEmpty() ? cue.section : cue.footer_label);
    setProperty("cue-section-color", CueGridWidget::footer_color_for_section(cue.section));
    setProperty("cue-background-path", cue.background_path);
    setProperty("cue-show-text", cue.show_text);
    setProperty("cue-live", false);
    setProperty("cue-drop-target", false);
    setToolTip(cue.summary);
    setAccessibleName(QStringLiteral("Cue %1: %2")
                          .arg(cue.number > 0 ? QString::number(cue.number)
                                               : QString::fromStdString(cue.id.value),
                               cue.summary));
    slide_renderer_.set_content(media::SlideRenderData{
        cue.summary,
        cue.background_path,
        cue.background_fit,
        cue.show_text,
        true,
        {},
        {},
        cue.text_style,
    });
    if (media::is_video_path(cue_.background_path)) {
        media::request_video_thumbnail(
            cue_.background_path.toStdString(), this, [this](QImage) { update(); });
    }
}

int CueGridWidget::CueCard::heightForWidth(int width) const {
    const int preview_width = std::max(1, width - 4);
    const int preview_height =
        static_cast<int>(std::lround(static_cast<double>(preview_width) * 9.0 / 16.0));
    return std::max(100, preview_height + 36);
}

bool CueGridWidget::CueCard::hasHeightForWidth() const {
    return true;
}

QSize CueGridWidget::CueCard::sizeHint() const {
    return {240, heightForWidth(240)};
}

QSize CueGridWidget::CueCard::minimumSizeHint() const {
    return {120, heightForWidth(120)};
}

QRect CueGridWidget::CueCard::preview_rect() const {
    constexpr int border = 2;
    constexpr int footer = 32;
    return rect().adjusted(border, border, -border, -footer - border);
}

void CueGridWidget::CueCard::set_live(bool live) {
    setProperty("cue-live", live);
    update();
}

void CueGridWidget::CueCard::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        owner_.handle_left_click(cue_.id);
    } else if (event->button() == Qt::RightButton) {
        owner_.handle_right_click(cue_.id, mapToGlobal(event->position().toPoint()));
    }
    event->accept();
}

void CueGridWidget::CueCard::paintEvent(QPaintEvent*) {
    const auto& p = ThemeManager::instance().palette();
    QPainter painter{this};
    painter.fillRect(rect(), p.cue_card_bg);
    const auto preview = preview_rect();
    slide_renderer_.paint(painter, preview);

    const QRect footer{2, height() - 34, width() - 4, 32};
    painter.fillRect(footer, CueGridWidget::footer_color_for_section(cue_.section));
    painter.setPen(Qt::white);
    const int footer_px = std::clamp(width() / 15, 12, 16);
    QFont footer_font = painter.font();
    footer_font.setPixelSize(footer_px);
    footer_font.setBold(true);
    painter.setFont(footer_font);
    const auto number = cue_.number > 0
                            ? QString::number(cue_.number)
                            : QString::fromStdString(cue_.id.value);
    const QFontMetrics num_fm{footer_font};
    const int number_width = num_fm.horizontalAdvance(number);
    const QRect number_rect = footer.adjusted(6, 0, -6, 0);
    painter.drawText(number_rect,
                     Qt::AlignVCenter | Qt::AlignLeft,
                     num_fm.elidedText(number, Qt::ElideRight, number_rect.width()));

    const auto footer_label = cue_.footer_label.isEmpty() ? cue_.section : cue_.footer_label;
    if (!footer_label.isEmpty()) {
        const int label_left = 6 + number_width + 8;
        const QRect label_rect = footer.adjusted(label_left, 0, -6, 0);
        if (label_rect.width() > 6) {
            QFont label_font = footer_font;
            label_font.setBold(false);
            painter.setFont(label_font);
            const QFontMetrics label_fm{label_font};
            painter.drawText(
                label_rect,
                Qt::AlignVCenter | Qt::AlignLeft,
                label_fm.elidedText(footer_label, Qt::ElideRight, label_rect.width()));
        }
    }

    const auto live = property("cue-live").toBool();
    const auto drop_target = property("cue-drop-target").toBool();
    painter.setPen(QPen{drop_target
                            ? p.drop_highlight
                            : live || hasFocus()
                                  ? p.accent
                                  : underMouse() ? p.border_hover : p.cue_card_border,
                        static_cast<qreal>(drop_target || live ? 2 : 1)});
    painter.drawRect(rect().adjusted(1, 1, -2, -2));
}

}  // namespace shekinah::ui
