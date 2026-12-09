#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QTest>
#include <QTimer>

#include <fstream>

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/media/audience_output.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/main_window.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/playlist_name_dialog.hpp"
#include "shekinah/ui/service_order_widget.hpp"
#include "shekinah/ui/stage_output_window.hpp"
#include "shekinah/storage/project_session.hpp"
#include "presentation_control_coordinator.hpp"
#include "test_project.hpp"
#include "window_resource_coordinator.hpp"

using namespace shekinah::ui;

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_main_window_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("main window composes the operator page and bottom Library dock") {
    ensure_qapplication();
    ShekinahWindow window;
    REQUIRE(window.windowTitle() == QStringLiteral("Shekinah"));
    REQUIRE_FALSE(window.windowIcon().isNull());
    REQUIRE_FALSE(window.windowIcon().pixmap(64, 64).isNull());
    REQUIRE_FALSE(window.audience_output()->windowIcon().isNull());
    REQUIRE(window.centralWidget()->objectName() == QStringLiteral("operator-page"));
    REQUIRE(window.findChild<QWidget*>(QStringLiteral("library-dock")) != nullptr);
    REQUIRE(window.findChild<QAction*>(QStringLiteral("show-audience-output")) != nullptr);
    REQUIRE(window.findChild<QAction*>(QStringLiteral("show-stage-output-window")) != nullptr);
    REQUIRE(window.findChild<QAction*>(QStringLiteral("hide-stage-output")) != nullptr);
    REQUIRE(window.findChild<QMenu*>(QStringLiteral("stage-output-screen-menu")) != nullptr);
    REQUIRE(window.findChild<QAction*>(QStringLiteral("show-stage-output-screen-0")) != nullptr);
    REQUIRE(window.findChild<QWidget*>(QStringLiteral("presentation-section")) != nullptr);
}

TEST_CASE("main window exposes project and presentation actions") {
    ensure_qapplication();
    ShekinahWindow window;

    const auto require_action = [&](const QString& name) {
        auto* action = window.findChild<QAction*>(name);
        REQUIRE(action != nullptr);
        return action;
    };
    REQUIRE(require_action(QStringLiteral("new-project"))->shortcut() == QKeySequence::New);
    REQUIRE(require_action(QStringLiteral("open-project"))->shortcut() == QKeySequence::Open);
    REQUIRE(require_action(QStringLiteral("export-project-backup"))->text() ==
            QStringLiteral("Export Project Backup..."));
    REQUIRE(require_action(QStringLiteral("restore-project-backup"))->text() ==
            QStringLiteral("Restore Project Backup..."));
    REQUIRE(require_action(QStringLiteral("previous-cue"))->shortcut() == QKeySequence{Qt::Key_PageUp});
    REQUIRE(require_action(QStringLiteral("next-cue"))->shortcut() == QKeySequence{Qt::Key_PageDown});
    REQUIRE(require_action(QStringLiteral("clear-program"))->shortcut() == QKeySequence{Qt::Key_Escape});
    REQUIRE(require_action(QStringLiteral("blackout"))->shortcut() == QKeySequence{Qt::Key_F1});
    REQUIRE(require_action(QStringLiteral("previous-cue"))->shortcuts().contains(
        QKeySequence{Qt::Key_Left}));
    REQUIRE(require_action(QStringLiteral("next-cue"))->shortcuts().contains(
        QKeySequence{Qt::Key_Right}));
    REQUIRE(require_action(QStringLiteral("next-cue"))->shortcuts().contains(
        QKeySequence{Qt::Key_Space}));
    REQUIRE(require_action(QStringLiteral("clear-text-layer"))->shortcut() ==
            QKeySequence{Qt::Key_F2});
    REQUIRE(require_action(QStringLiteral("blackout"))->shortcuts().contains(
        QKeySequence{Qt::Key_F1}));
    REQUIRE(require_action(QStringLiteral("edit-stage-notes"))->text() ==
            QStringLiteral("Edit Stage Notes..."));
    auto* safety_lock = require_action(QStringLiteral("output-safety-lock"));
    REQUIRE(safety_lock->isCheckable());
    REQUIRE_FALSE(safety_lock->isChecked());
    REQUIRE(require_action(QStringLiteral("remote-control-start"))->text() ==
            QStringLiteral("Start Local Server"));
    REQUIRE(require_action(QStringLiteral("remote-control-start-lan"))->text() ==
            QStringLiteral("Start LAN Server"));
    REQUIRE(require_action(QStringLiteral("remote-control-stop"))->text() ==
            QStringLiteral("Stop Server"));
    REQUIRE(require_action(QStringLiteral("remote-control-pairing"))->text() ==
            QStringLiteral("Show Pairing Token"));
}

TEST_CASE("main window stage output persists its project timer") {
    ensure_qapplication();
    auto project = TestProject::create();
    {
        ShekinahWindow window;
        REQUIRE(window.open_project(project.root() / "Sunday"));

        auto* show_stage = window.findChild<QAction*>(QStringLiteral("show-stage-output-window"));
        REQUIRE(show_stage != nullptr);
        show_stage->trigger();

        StageOutputWindow* stage_window = nullptr;
        for (auto* top_level : QApplication::topLevelWidgets()) {
            if (top_level != nullptr &&
                top_level->objectName() == QStringLiteral("stage-output-window")) {
                stage_window = static_cast<StageOutputWindow*>(top_level);
                break;
            }
        }
        REQUIRE(stage_window != nullptr);
        auto* duration = stage_window->findChild<QSpinBox*>(QStringLiteral("stage-timer-duration"));
        auto* start_pause = stage_window->findChild<QPushButton*>(
            QStringLiteral("stage-timer-start-pause"));
        REQUIRE(duration != nullptr);
        REQUIRE(start_pause != nullptr);

        duration->setValue(3);
        start_pause->click();
        REQUIRE(stage_window->stage_widget()->timer().running);
    }

    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));
    const auto timer = session.load_stage_timer();
    REQUIRE(timer);
    REQUIRE(timer->total_seconds == 180);
    REQUIRE(timer->elapsed_seconds == 0);
    REQUIRE(timer->running);
}

TEST_CASE("main window creates an active blank playlist from the toolbar") {
    ensure_qapplication();
    auto project = TestProject::create();
    ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));

    auto* new_button = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("playlist-new"));
    REQUIRE(new_button != nullptr);
    auto* selector = window.operator_page()->service_order_widget()->findChild<QComboBox*>(
        QStringLiteral("playlist-selector"));
    REQUIRE(selector != nullptr);
    REQUIRE(selector->count() == 1);
    new_button->click();

    auto* dialog = window.findChild<QDialog*>(QStringLiteral("playlist-name-dialog"));
    REQUIRE(dialog != nullptr);
    auto* playlist_dialog = static_cast<PlaylistNameDialog*>(dialog);
    auto* title = playlist_dialog->findChild<QLineEdit*>(QStringLiteral("playlist-name"));
    auto* buttons = playlist_dialog->findChild<QDialogButtonBox*>(
        QStringLiteral("playlist-name-buttons"));
    REQUIRE(title != nullptr);
    REQUIRE(buttons != nullptr);
    title->setText(QStringLiteral("Evening Service"));
    buttons->button(QDialogButtonBox::Save)->click();
    QTest::qWait(20);

    REQUIRE(selector->count() == 2);
    REQUIRE(selector->currentText() == QStringLiteral("Evening Service"));
    REQUIRE(window.operator_page()->service_order_widget()->count() == 0);
}

TEST_CASE("main window renames a playlist and rejects duplicate titles") {
    ensure_qapplication();
    auto project = TestProject::create();
    ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));

    auto* new_button = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("playlist-new"));
    REQUIRE(new_button != nullptr);
    new_button->click();
    auto* new_dialog = window.findChild<QDialog*>(QStringLiteral("playlist-name-dialog"));
    REQUIRE(new_dialog != nullptr);
    auto* new_title = new_dialog->findChild<QLineEdit*>(QStringLiteral("playlist-name"));
    auto* new_buttons = new_dialog->findChild<QDialogButtonBox*>(
        QStringLiteral("playlist-name-buttons"));
    REQUIRE(new_title != nullptr);
    REQUIRE(new_buttons != nullptr);
    new_title->setText(QStringLiteral("Evening Service"));
    new_buttons->button(QDialogButtonBox::Save)->click();
    QTest::qWait(20);

    auto* rename_button = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("playlist-rename"));
    auto* selector = window.operator_page()->service_order_widget()->findChild<QComboBox*>(
        QStringLiteral("playlist-selector"));
    REQUIRE(rename_button != nullptr);
    REQUIRE(selector != nullptr);
    rename_button->click();

    auto* rename_dialog = window.findChild<QDialog*>(QStringLiteral("playlist-name-dialog"));
    REQUIRE(rename_dialog != nullptr);
    auto* rename_title = rename_dialog->findChild<QLineEdit*>(QStringLiteral("playlist-name"));
    auto* rename_error = rename_dialog->findChild<QLabel*>(QStringLiteral("playlist-name-error"));
    auto* rename_buttons = rename_dialog->findChild<QDialogButtonBox*>(
        QStringLiteral("playlist-name-buttons"));
    REQUIRE(rename_title != nullptr);
    REQUIRE(rename_error != nullptr);
    REQUIRE(rename_buttons != nullptr);
    REQUIRE(rename_title->text() == QStringLiteral("Evening Service"));

    rename_title->setText(QStringLiteral("Service Order"));
    rename_buttons->button(QDialogButtonBox::Save)->click();
    REQUIRE(rename_dialog->isVisible());
    REQUIRE(rename_error->isVisible());
    REQUIRE_FALSE(rename_error->text().isEmpty());

    rename_title->setText(QStringLiteral("Sunday Evening"));
    rename_buttons->button(QDialogButtonBox::Save)->click();
    QTest::qWait(20);
    REQUIRE(selector->currentText() == QStringLiteral("Sunday Evening"));
}

TEST_CASE("main window prevents deleting the final playlist and falls back after deletion") {
    ensure_qapplication();
    auto project = TestProject::create();
    ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));

    auto* delete_button = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("playlist-delete"));
    auto* new_button = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("playlist-new"));
    auto* selector = window.operator_page()->service_order_widget()->findChild<QComboBox*>(
        QStringLiteral("playlist-selector"));
    REQUIRE(delete_button != nullptr);
    REQUIRE(new_button != nullptr);
    REQUIRE(selector != nullptr);
    REQUIRE_FALSE(delete_button->isEnabled());

    new_button->click();
    auto* new_dialog = window.findChild<QDialog*>(QStringLiteral("playlist-name-dialog"));
    REQUIRE(new_dialog != nullptr);
    auto* new_title = new_dialog->findChild<QLineEdit*>(QStringLiteral("playlist-name"));
    auto* new_buttons = new_dialog->findChild<QDialogButtonBox*>(
        QStringLiteral("playlist-name-buttons"));
    REQUIRE(new_title != nullptr);
    REQUIRE(new_buttons != nullptr);
    new_title->setText(QStringLiteral("Evening Service"));
    new_buttons->button(QDialogButtonBox::Save)->click();
    QTest::qWait(20);
    REQUIRE(delete_button->isEnabled());

    QTimer::singleShot(0, [] {
        for (auto* widget : QApplication::topLevelWidgets()) {
            auto* message = qobject_cast<QMessageBox*>(widget);
            if (message != nullptr) {
                message->button(QMessageBox::Yes)->click();
                return;
            }
        }
    });
    delete_button->click();
    QTest::qWait(20);

    REQUIRE(selector->count() == 1);
    REQUIRE(selector->currentText() == QStringLiteral("Service Order"));
    REQUIRE_FALSE(delete_button->isEnabled());
}

TEST_CASE("main window adds library content to the active playlist") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto first_source = project.root() / "first.txt";
    const auto second_source = project.root() / "second.txt";
    std::ofstream{first_source} << "# First Song\n[Verse]\nFirst\n";
    std::ofstream{second_source} << "# Second Song\n[Verse]\nSecond\n";

    ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));
    const auto first = window.import_song_file(first_source);
    const auto second = window.import_song_file(second_source);
    REQUIRE(first);
    REQUIRE(second);
    window.library_dock()->add_song(*first);
    window.library_dock()->add_song(*second);

    auto* new_button = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("playlist-new"));
    auto* selector = window.operator_page()->service_order_widget()->findChild<QComboBox*>(
        QStringLiteral("playlist-selector"));
    REQUIRE(new_button != nullptr);
    REQUIRE(selector != nullptr);
    new_button->click();
    auto* new_dialog = window.findChild<QDialog*>(QStringLiteral("playlist-name-dialog"));
    REQUIRE(new_dialog != nullptr);
    auto* new_title = new_dialog->findChild<QLineEdit*>(QStringLiteral("playlist-name"));
    auto* new_buttons = new_dialog->findChild<QDialogButtonBox*>(
        QStringLiteral("playlist-name-buttons"));
    REQUIRE(new_title != nullptr);
    REQUIRE(new_buttons != nullptr);
    new_title->setText(QStringLiteral("Evening Service"));
    new_buttons->button(QDialogButtonBox::Save)->click();
    QTest::qWait(20);

    window.library_dock()->show_songs();
    window.library_dock()->activate_song_row(1);
    REQUIRE(window.operator_page()->service_order_widget()->count() == 1);
    REQUIRE(window.operator_page()->service_order_widget()->items()[0].label ==
            QStringLiteral("Second Song"));

    selector->setCurrentIndex(0);
    QTest::qWait(20);
    REQUIRE(window.operator_page()->service_order_widget()->count() == 0);
    selector->setCurrentIndex(1);
    QTest::qWait(20);
    REQUIRE(window.operator_page()->service_order_widget()->count() == 1);
    REQUIRE(window.operator_page()->service_order_widget()->items()[0].label ==
            QStringLiteral("Second Song"));
}

TEST_CASE("switching playlists preserves Program until a new cue is clicked") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto first_source = project.root() / "first.txt";
    const auto second_source = project.root() / "second.txt";
    std::ofstream{first_source} << "# First Song\n[Verse]\nFirst\n";
    std::ofstream{second_source} << "# Second Song\n[Verse]\nSecond\n";

    ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));
    const auto first = window.import_song_file(first_source);
    const auto second = window.import_song_file(second_source);
    REQUIRE(first);
    REQUIRE(second);
    window.library_dock()->add_song(*first);
    window.library_dock()->add_song(*second);
    window.library_dock()->show_songs();
    window.library_dock()->activate_song_row(0);

    auto* new_button = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("playlist-new"));
    auto* selector = window.operator_page()->service_order_widget()->findChild<QComboBox*>(
        QStringLiteral("playlist-selector"));
    REQUIRE(new_button != nullptr);
    REQUIRE(selector != nullptr);
    new_button->click();
    auto* new_dialog = window.findChild<QDialog*>(QStringLiteral("playlist-name-dialog"));
    REQUIRE(new_dialog != nullptr);
    auto* new_title = new_dialog->findChild<QLineEdit*>(QStringLiteral("playlist-name"));
    auto* new_buttons = new_dialog->findChild<QDialogButtonBox*>(
        QStringLiteral("playlist-name-buttons"));
    REQUIRE(new_title != nullptr);
    REQUIRE(new_buttons != nullptr);
    new_title->setText(QStringLiteral("Evening Service"));
    new_buttons->button(QDialogButtonBox::Save)->click();
    QTest::qWait(20);

    window.library_dock()->activate_song_row(1);
    REQUIRE(window.operator_page()->service_order_widget()->count() == 1);
    selector->setCurrentIndex(0);
    QTest::qWait(20);
    window.show();
    QTest::qWait(20);
    auto* first_cue = window.operator_page()->cue_grid()->findChild<QWidget*>(
        QStringLiteral("cue-%1").arg(QString::fromStdString(first->slides.front().id.value)));
    REQUIRE(first_cue != nullptr);
    QTest::mouseClick(first_cue, Qt::LeftButton, Qt::NoModifier, first_cue->rect().center());
    const auto before_switch = window.audience_output()->program();
    REQUIRE(before_switch.live_cue.has_value());

    selector->setCurrentIndex(1);
    QTest::qWait(20);
    REQUIRE(window.audience_output()->program() == before_switch);
    REQUIRE(window.operator_page()->service_order_widget()->items()[0].label ==
            QStringLiteral("Second Song"));

    auto* second_cue = window.operator_page()->cue_grid()->findChild<QWidget*>(
        QStringLiteral("cue-%1").arg(QString::fromStdString(second->slides.front().id.value)));
    REQUIRE(second_cue != nullptr);
    QTest::mouseClick(second_cue, Qt::LeftButton, Qt::NoModifier, second_cue->rect().center());
    REQUIRE(window.audience_output()->program().live_cue.has_value());
    REQUIRE(window.audience_output()->program().live_cue->content ==
            shekinah::domain::ContentRef::song(second->id.value));
}

TEST_CASE("main window exposes configurable lyrics transition controls") {
    ensure_qapplication();
    ShekinahWindow window;

    auto* fade = window.findChild<QAction*>(QStringLiteral("lyrics-transition-fade"));
    auto* none = window.findChild<QAction*>(QStringLiteral("lyrics-transition-none"));
    auto* duration = window.findChild<QAction*>(QStringLiteral("lyrics-transition-duration"));
    REQUIRE(fade != nullptr);
    REQUIRE(none != nullptr);
    REQUIRE(duration != nullptr);

    fade->trigger();
    auto* output = window.audience_output();
    output->present(shekinah::domain::ProgramState{
        shekinah::domain::ProgramMode::cue,
        shekinah::domain::CueRef{
            shekinah::domain::ContentRef::song("song-a"),
            shekinah::domain::CueId{"slide-1"}},
    });
    output->set_live_text(QStringLiteral("First"));
    output->set_live_text(QStringLiteral("Second"));
    REQUIRE(output->lyrics_transition_active());

    none->trigger();
    output->set_live_text(QStringLiteral("Third"));
    REQUIRE_FALSE(output->lyrics_transition_active());
}

TEST_CASE("main window exposes observable low-resource presentation mode") {
    ensure_qapplication();
    ShekinahWindow window;
    auto* low_resource = window.findChild<QAction*>(QStringLiteral("performance-low-resource"));
    auto* balanced = window.findChild<QAction*>(QStringLiteral("performance-balanced"));
    REQUIRE(low_resource != nullptr);
    REQUIRE(balanced != nullptr);

    low_resource->trigger();
    auto* output = window.audience_output();
    REQUIRE(output->performance_profile().mode == shekinah::media::PerformanceMode::low_resource);
    REQUIRE(output->performance_profile().operator_preview_width == 640);

    balanced->trigger();
    REQUIRE(output->performance_profile().mode == shekinah::media::PerformanceMode::balanced);
}

TEST_CASE("main window applies the bounded live-media admission thresholds") {
    ensure_qapplication();
    ShekinahWindow window;

    window.sample_memory_usage(270'000'000);
    REQUIRE(window.last_working_set_bytes() == 270'000'000);
    REQUIRE_FALSE(window.live_media_admitted());

    window.sample_memory_usage(100'000'000);
    REQUIRE(window.live_media_admitted());
}

TEST_CASE("window resource coordinator owns pressure transitions and cache purges") {
    shekinah::ui::WindowResourceCoordinator resources;
    int purge_count = 0;
    resources.set_purge_callback([&purge_count] { ++purge_count; });

    resources.sample(220'000'000);
    REQUIRE(purge_count == 1);
    REQUIRE(resources.last_working_set_bytes() == 220'000'000);
    REQUIRE(resources.live_media_admitted());

    resources.sample(270'000'000);
    REQUIRE(purge_count == 1);
    REQUIRE_FALSE(resources.live_media_admitted());

    resources.sample(100'000'000);
    REQUIRE(resources.live_media_admitted());
}

TEST_CASE("presentation control coordinator owns operator commands") {
    shekinah::application::PresentationService presentation;
    presentation.register_song(shekinah::domain::Song{
        shekinah::domain::SongId{"song"},
        "Song",
        std::nullopt,
        {
            shekinah::domain::Slide{
                shekinah::domain::CueId{"cue-1"}, "Verse", {"One"}, std::nullopt},
            shekinah::domain::Slide{
                shekinah::domain::CueId{"cue-2"}, "Chorus", {"Two"}, std::nullopt},
        },
    });
    REQUIRE(presentation.set_service_order({shekinah::domain::ServiceOrderItem{
        shekinah::domain::ServiceOrderItemId{"item"},
        shekinah::domain::ContentRef::song("song"),
        0,
    }}));

    shekinah::ui::PresentationControlCoordinator controls{presentation};
    REQUIRE(controls.select_service_item(shekinah::domain::ServiceOrderItemId{"item"}));
    REQUIRE(controls.take_live(shekinah::domain::CueId{"cue-2"}));
    REQUIRE(controls.previous());
    REQUIRE(presentation.program().live_cue->cue == shekinah::domain::CueId{"cue-1"});
    REQUIRE(controls.next());
    REQUIRE(presentation.program().live_cue->cue == shekinah::domain::CueId{"cue-2"});

    REQUIRE(controls.black());
    REQUIRE(presentation.program().mode == shekinah::domain::ProgramMode::black);
    controls.clear();
    REQUIRE(presentation.program().mode == shekinah::domain::ProgramMode::clear);
}

TEST_CASE("main window resizes smoothly to compact laptop and split-screen dimensions") {
    ensure_qapplication();
    ShekinahWindow window;
    window.show();
    QTest::qWait(30);

    for (const QSize target : {QSize{860, 560}, QSize{1024, 640}, QSize{1280, 720}}) {
        window.resize(target);
        QTest::qWait(30);
        REQUIRE(window.width() <= target.width() + 2);
        REQUIRE(window.height() <= target.height() + 2);
        for (const auto& child_name : {
                 QStringLiteral("service-order"),
                 QStringLiteral("cue-grid"),
                 QStringLiteral("program-status"),
                 QStringLiteral("library-dock"),
             }) {
            auto* pane = window.findChild<QWidget*>(child_name);
            REQUIRE(pane != nullptr);
            REQUIRE(pane->isVisible());
            REQUIRE(pane->width() > 0);
            REQUIRE(pane->height() > 0);
        }
    }
}
