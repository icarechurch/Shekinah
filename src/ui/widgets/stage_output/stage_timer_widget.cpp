#include "shekinah/ui/stage_timer_widget.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>

#include <utility>

namespace shekinah::ui {
namespace {

QString format_duration(std::int64_t seconds) {
    const auto minutes = seconds / 60;
    const auto remainder = seconds % 60;
    return QStringLiteral("%1:%2").arg(minutes, 2, 10, QLatin1Char('0')).arg(
        remainder, 2, 10, QLatin1Char('0'));
}

}  // namespace

StageTimerWidget::StageTimerWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("stage-timer"));
    auto* layout = new QHBoxLayout{this};
    layout->setContentsMargins(0, 6, 0, 0);

    auto* label = new QLabel{QStringLiteral("Timer"), this};
    label->setObjectName(QStringLiteral("stage-timer-label"));
    layout->addWidget(label);

    display_label_ = new QLabel{this};
    display_label_->setObjectName(QStringLiteral("stage-timer-display"));
    layout->addWidget(display_label_);

    duration_spin_ = new QSpinBox{this};
    duration_spin_->setObjectName(QStringLiteral("stage-timer-duration"));
    duration_spin_->setRange(0, 24 * 60);
    duration_spin_->setSuffix(QStringLiteral(" min"));
    duration_spin_->setToolTip(QStringLiteral("Countdown duration"));
    layout->addWidget(duration_spin_);

    start_pause_button_ = new QPushButton{this};
    start_pause_button_->setObjectName(QStringLiteral("stage-timer-start-pause"));
    layout->addWidget(start_pause_button_);

    reset_button_ = new QPushButton{QStringLiteral("Reset"), this};
    reset_button_->setObjectName(QStringLiteral("stage-timer-reset"));
    layout->addWidget(reset_button_);
    layout->addStretch();

    ticker_ = new QTimer{this};
    ticker_->setInterval(1000);
    connect(ticker_, &QTimer::timeout, this, &StageTimerWidget::advance);
    connect(start_pause_button_, &QPushButton::clicked, this, &StageTimerWidget::start_pause);
    connect(reset_button_, &QPushButton::clicked, this, &StageTimerWidget::reset);
    connect(duration_spin_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int minutes) {
        timer_.total_seconds = static_cast<std::int64_t>(minutes) * 60;
        timer_.elapsed_seconds = 0;
        timer_.running = false;
        ticker_->stop();
        changed();
    });
    refresh();
}

void StageTimerWidget::set_timer(domain::StageTimer timer) {
    timer_ = timer;
    {
        const QSignalBlocker blocker{duration_spin_};
        duration_spin_->setValue(static_cast<int>(timer_.total_seconds / 60));
    }
    if (timer_.running) {
        ticker_->start();
    } else {
        ticker_->stop();
    }
    refresh();
}

void StageTimerWidget::set_change_handler(std::function<void(domain::StageTimer)> handler) {
    change_handler_ = std::move(handler);
}

void StageTimerWidget::start_pause() {
    if (timer_.running) {
        timer_.running = false;
        ticker_->stop();
    } else {
        if (timer_.total_seconds == 0) {
            return;
        }
        if (timer_.remaining_seconds() == 0) {
            timer_.elapsed_seconds = 0;
        }
        timer_.running = true;
        ticker_->start();
    }
    changed();
}

void StageTimerWidget::reset() {
    timer_.running = false;
    timer_.elapsed_seconds = 0;
    ticker_->stop();
    changed();
}

void StageTimerWidget::advance() {
    if (!timer_.running) {
        return;
    }
    ++timer_.elapsed_seconds;
    if (timer_.remaining_seconds() == 0) {
        timer_.running = false;
        ticker_->stop();
    }
    changed();
}

void StageTimerWidget::refresh() {
    display_label_->setText(format_duration(timer_.remaining_seconds()));
    start_pause_button_->setText(timer_.running ? QStringLiteral("Pause")
                                                : QStringLiteral("Start"));
}

void StageTimerWidget::changed() {
    refresh();
    if (change_handler_) {
        change_handler_(timer_);
    }
}

}  // namespace shekinah::ui
