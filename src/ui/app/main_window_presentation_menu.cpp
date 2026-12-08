#include "shekinah/ui/main_window.hpp"

#include <QAction>
#include <QList>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>

#include "operator_feature_services.hpp"
#include "presentation_control_coordinator.hpp"

#include "stage_output_coordinator.hpp"

namespace shekinah::ui {

void ShekinahWindow::configure_presentation_menu() {
    auto* presentation_menu = menuBar()->addMenu(QStringLiteral("Presentation"));
    const auto add_presentation_action = [&](const QString& label,
                                             const QString& object_name,
                                             const QList<QKeySequence>& shortcuts,
                                             auto handler) {
        auto* action = presentation_menu->addAction(label);
        action->setObjectName(object_name);
        action->setShortcuts(shortcuts);
        action->setShortcutContext(Qt::WindowShortcut);
        QObject::connect(action, &QAction::triggered, this, handler);
    };
    add_presentation_action(QStringLiteral("Previous Cue"), QStringLiteral("previous-cue"),
                            QList<QKeySequence>{
                                QKeySequence{Qt::Key_PageUp},
                                QKeySequence{Qt::Key_Left},
                                QKeySequence{Qt::Key_Up},
                            }, [this] {
                                if (operator_services_->presentation_control().previous()) {
                                    update_program_status();
                                }
                            });
    add_presentation_action(QStringLiteral("Next Cue"), QStringLiteral("next-cue"),
                            QList<QKeySequence>{
                                QKeySequence{Qt::Key_PageDown},
                                QKeySequence{Qt::Key_Right},
                                QKeySequence{Qt::Key_Down},
                                QKeySequence{Qt::Key_Space},
                            }, [this] {
                                if (operator_services_->presentation_control().next()) {
                                    update_program_status();
                                }
                            });
    add_presentation_action(QStringLiteral("Clear Screen"), QStringLiteral("clear-program"),
                            QList<QKeySequence>{QKeySequence{Qt::Key_Escape}}, [this] {
                                const auto result = operator_services_->presentation_control().clear_screen();
                                if (result) {
                                    update_program_status();
                                } else {
                                    statusBar()->showMessage(
                                        QString::fromStdString(result.error().message), 5000);
                                }
                            });
    add_presentation_action(QStringLiteral("Clear Text Layer"), QStringLiteral("clear-text-layer"),
                            QList<QKeySequence>{QKeySequence{Qt::Key_F2}}, [this] {
                                const auto result = operator_services_->presentation_control().clear_text_layer();
                                if (result) {
                                    update_program_status();
                                } else {
                                    statusBar()->showMessage(
                                        QString::fromStdString(result.error().message), 5000);
                                }
                            });
    add_presentation_action(QStringLiteral("Blackout"), QStringLiteral("blackout"),
                            QList<QKeySequence>{
                                QKeySequence{Qt::Key_F1},
                                QKeySequence{Qt::Key_B},
                            }, [this] {
                                const auto result = operator_services_->presentation_control().black();
                                if (result) {
                                    update_program_status();
                                } else {
                                    statusBar()->showMessage(
                                        QString::fromStdString(result.error().message), 5000);
                                }
                            });
    auto* safety_action = presentation_menu->addAction(QStringLiteral("Output Safety Lock"));
    safety_action->setObjectName(QStringLiteral("output-safety-lock"));
    safety_action->setCheckable(true);
    safety_action->setChecked(
        operator_services_->presentation_control().output_safety().state().locked);
    QObject::connect(safety_action, &QAction::toggled, this, [this](bool locked) {
        operator_services_->presentation_control().output_safety().set_locked(locked);
        ++remote_revision_;
        statusBar()->showMessage(
            locked ? QStringLiteral("Output safety lock enabled")
                   : QStringLiteral("Output safety lock disabled"),
            4000);
    });
    presentation_menu->addSeparator();
    add_presentation_action(QStringLiteral("Edit Stage Notes..."), QStringLiteral("edit-stage-notes"),
                            {}, [this] { edit_stage_notes(); });
}

}  // namespace shekinah::ui
