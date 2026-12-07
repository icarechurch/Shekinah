#include "shekinah/ui/stage_output_window.hpp"

#include <QGuiApplication>
#include <QScreen>

#include <utility>

namespace shekinah::ui {

StageOutputWindow::StageOutputWindow(QWidget* parent) : QMainWindow(parent) {
    setObjectName(QStringLiteral("stage-output-window"));
    setWindowTitle(QStringLiteral("Shekinah Stage / Confidence"));
    stage_widget_ = new StageOutputWidget{this};
    setCentralWidget(stage_widget_);
    resize(1280, 720);
}

StageOutputWindow::~StageOutputWindow() = default;

void StageOutputWindow::set_snapshot(application::StageOutputSnapshot snapshot) {
    stage_widget_->set_snapshot(std::move(snapshot));
}

void StageOutputWindow::set_notes(QString notes) {
    stage_widget_->set_notes(std::move(notes));
}

void StageOutputWindow::set_timer(domain::StageTimer timer) {
    stage_widget_->set_timer(timer);
}

void StageOutputWindow::set_timer_change_handler(
    std::function<void(domain::StageTimer)> handler) {
    stage_widget_->set_timer_change_handler(std::move(handler));
}

void StageOutputWindow::show_fullscreen(QScreen* screen) {
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen == nullptr) {
        return;
    }
    setWindowFlag(Qt::Window, true);
    setGeometry(screen->geometry());
    showFullScreen();
}

void StageOutputWindow::show_movable() {
    setWindowFlag(Qt::Window, true);
    showNormal();
}

}  // namespace shekinah::ui
