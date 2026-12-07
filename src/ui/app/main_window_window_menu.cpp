#include "shekinah/ui/main_window.hpp"

#include "audience_output_coordinator.hpp"
#include "stage_output_coordinator.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"

#include <QAction>
#include <QGuiApplication>
#include <QMenu>
#include <QMenuBar>
#include <QScreen>

namespace shekinah::ui {

void ShekinahWindow::configure_window_menu() {
    auto* window_menu = menuBar()->addMenu(QStringLiteral("Window"));
    auto* audience_action = window_menu->addAction(QStringLiteral("Show Audience Output"));
    audience_action->setObjectName(QStringLiteral("show-audience-output"));
    QObject::connect(audience_action, &QAction::triggered, this, [this] {
        audience_output_services_->show_movable();
        operator_page_->program_status()->set_output_status(
            QStringLiteral("Output: Window"), QStringLiteral("Audience window"), true);
    });

    auto* stage_menu = window_menu->addMenu(QStringLiteral("Stage Output"));
    stage_menu->setObjectName(QStringLiteral("stage-output-menu"));
    auto* stage_window_action = stage_menu->addAction(QStringLiteral("Stage Window (Movable)"));
    stage_window_action->setObjectName(QStringLiteral("show-stage-output-window"));
    QObject::connect(stage_window_action, &QAction::triggered, this, [this] {
        stage_output_services_->show_movable();
        operator_page_->program_status()->set_output_status(
            QStringLiteral("Stage: Window"), QStringLiteral("Stage confidence"), true);
    });

    auto* stage_screen_menu = stage_menu->addMenu(QStringLiteral("Stage Full-Screen On"));
    stage_screen_menu->setObjectName(QStringLiteral("stage-output-screen-menu"));
    const auto screens = QGuiApplication::screens();
    for (int index = 0; index < screens.size(); ++index) {
        auto* screen = screens.at(index);
        if (screen == nullptr) {
            continue;
        }
        const QRect geometry = screen->geometry();
        auto* action = stage_screen_menu->addAction(
            QStringLiteral("Monitor %1 (%2 x %3)").arg(index + 1).arg(geometry.width()).arg(
                geometry.height()));
        action->setObjectName(QStringLiteral("show-stage-output-screen-%1").arg(index));
        QObject::connect(action, &QAction::triggered, this, [this, screen] {
            stage_output_services_->show_fullscreen(screen);
            operator_page_->program_status()->set_output_status(
                QStringLiteral("Stage: %1").arg(screen->name()),
                QStringLiteral("Stage full-screen"), true);
        });
    }

    auto* hide_stage_action = stage_menu->addAction(QStringLiteral("Hide Stage Output"));
    hide_stage_action->setObjectName(QStringLiteral("hide-stage-output"));
    QObject::connect(hide_stage_action, &QAction::triggered, this, [this] {
        stage_output_services_->hide();
        operator_page_->program_status()->set_output_status(
            QString{}, QStringLiteral("Stage output hidden"), false);
    });
}

}  // namespace shekinah::ui
