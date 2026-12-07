#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QDialogButtonBox>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QTest>

#include <algorithm>
#include <fstream>

#include "qt_drag_event_position.hpp"
#include "test_project.hpp"
#include "shekinah/media/audience_output.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/main_window.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"
#include "shekinah/ui/reflow_editor_dialog.hpp"
#include "shekinah/ui/reflow_text_edit.hpp"
#include "shekinah/ui/sermon_editor_dialog.hpp"
#include "shekinah/ui/service_order_widget.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/support/asset_drag.hpp"
#include "shekinah/ui/support/content_drag.hpp"
#include "shekinah/storage/content_repository.hpp"
#include "shekinah/storage/project_session.hpp"
#include "shekinah/storage/project_store.hpp"
#include "shekinah/storage/song_repository.hpp"
#include "service_order_coordinator.hpp"
#include "service_order_refresh_coordinator.hpp"
#include "service_order_view_coordinator.hpp"
#include "playlist_refresh_coordinator.hpp"
#include "cue_presentation_coordinator.hpp"
#include "cue_refresh_coordinator.hpp"
#include "program_status_coordinator.hpp"

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_project_session_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("opening a project restores reusable content in the Library") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto source = project.root() / "goodness.txt";
    std::ofstream{source} << "# Goodness\n[Verse]\nYou are good\n";

    shekinah::ui::ShekinahWindow first_window;
    REQUIRE(first_window.open_project(project.root() / "Sunday"));
    REQUIRE(first_window.import_song_file(source));

    shekinah::ui::ShekinahWindow reopened_window;
    REQUIRE(reopened_window.open_project(project.root() / "Sunday"));
    reopened_window.library_dock()->show_songs();

    REQUIRE(reopened_window.library_dock()->visible_content_count() == 1);
}

TEST_CASE("repeated service-order references survive a project reopen") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto source = project.root() / "goodness.txt";
    std::ofstream{source} << "# Goodness\n[Verse]\nYou are good\n";

    shekinah::ui::ShekinahWindow first_window;
    REQUIRE(first_window.open_project(project.root() / "Sunday"));
    const auto song = first_window.import_song_file(source);
    REQUIRE(song);
    first_window.library_dock()->add_song(*song);
    first_window.library_dock()->show_songs();
    first_window.library_dock()->activate_song_row(0);
    first_window.library_dock()->activate_song_row(0);
    REQUIRE(first_window.operator_page()->service_order_widget()->count() == 2);

    shekinah::ui::ShekinahWindow reopened_window;
    REQUIRE(reopened_window.open_project(project.root() / "Sunday"));

    const auto& items = reopened_window.operator_page()->service_order_widget()->items();
    REQUIRE(items.size() == 2);
    REQUIRE(items[0].label == "Goodness");
    REQUIRE(items[1].label == "Goodness");
}

TEST_CASE("dragging a Song into Presentations creates a removable reference") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto source = project.root() / "goodness.txt";
    std::ofstream{source} << "# Goodness\n[Verse]\nYou are good\n";

    shekinah::ui::ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));
    const auto song = window.import_song_file(source);
    REQUIRE(song);
    window.library_dock()->add_song(*song);
    window.library_dock()->show_songs();
    window.show();
    QTest::qWait(20);

    auto* songs = window.library_dock()->findChild<QListWidget*>(QStringLiteral("songs-list"));
    auto* presentations = window.operator_page()->service_order_widget()->findChild<QListWidget*>(
        QStringLiteral("service-order-list"));
    REQUIRE(songs != nullptr);
    REQUIRE(presentations != nullptr);
    REQUIRE(songs->count() == 1);
    REQUIRE(presentations->count() == 0);

    auto* mime = shekinah::ui::make_content_mime_data(
        shekinah::domain::ContentRef::song(song->id.value));
    const auto position =
        test_support::drag_event_position(presentations->viewport()->rect().center());
    QDragEnterEvent enter{position, Qt::CopyAction, mime, Qt::LeftButton, Qt::NoModifier};
    QApplication::sendEvent(presentations->viewport(), &enter);
    QDragMoveEvent move{position, Qt::CopyAction, mime, Qt::LeftButton, Qt::NoModifier};
    QApplication::sendEvent(presentations->viewport(), &move);
    QDropEvent drop{position, Qt::CopyAction, mime, Qt::LeftButton, Qt::NoModifier};
    QApplication::sendEvent(presentations->viewport(), &drop);
    delete mime;

    REQUIRE(drop.isAccepted());
    REQUIRE(presentations->count() == 1);
    REQUIRE(songs->count() == 1);

    window.operator_page()->service_order_widget()->select_row(0);
    auto* remove = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("service-order-remove"));
    REQUIRE(remove != nullptr);
    remove->click();
    QTest::qWait(20);

    REQUIRE(presentations->count() == 0);
    REQUIRE(songs->count() == 1);
    auto store = shekinah::storage::ProjectStore::create_or_open(project.root() / "Sunday");
    REQUIRE(store);
    shekinah::storage::SqliteContentRepository repository{*store};
    REQUIRE(repository.load_song(song->id));
}

TEST_CASE("service-order move controls persist the new reusable-content order") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto first_source = project.root() / "first.txt";
    const auto second_source = project.root() / "second.txt";
    std::ofstream{first_source} << "# First\n[Verse]\nFirst line\n";
    std::ofstream{second_source} << "# Second\n[Verse]\nSecond line\n";

    shekinah::ui::ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));
    const auto first = window.import_song_file(first_source);
    const auto second = window.import_song_file(second_source);
    REQUIRE(first);
    REQUIRE(second);
    window.library_dock()->add_song(*first);
    window.library_dock()->add_song(*second);
    window.library_dock()->show_songs();
    window.library_dock()->activate_song_row(0);
    window.library_dock()->activate_song_row(1);
    window.show();
    QTest::qWait(20);

    window.operator_page()->service_order_widget()->select_row(1);
    auto* move_up = window.operator_page()->service_order_widget()->findChild<QPushButton*>(
        QStringLiteral("service-order-move-up"));
    REQUIRE(move_up != nullptr);
    move_up->click();

    const auto& items = window.operator_page()->service_order_widget()->items();
    REQUIRE(items.size() == 2);
    REQUIRE(items[0].label == "Second");
    REQUIRE(items[1].label == "First");
}

TEST_CASE("service-order selection rebuilds cues and clicking a cue changes Program") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto source = project.root() / "goodness.txt";
    std::ofstream{source} << "# Goodness\n[Verse]\nYou are good\n\n[Chorus]\nAll the time\n";

    shekinah::ui::ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));
    const auto song = window.import_song_file(source);
    REQUIRE(song);
    window.library_dock()->add_song(*song);
    window.library_dock()->show_songs();
    window.library_dock()->activate_song_row(0);
    window.show();
    QTest::qWait(20);

    auto* chorus = window.operator_page()->cue_grid()->findChild<QWidget*>(
        QStringLiteral("cue-%1").arg(QString::fromStdString(song->slides[1].id.value)));
    REQUIRE(chorus != nullptr);
    QTest::mouseClick(chorus, Qt::LeftButton, Qt::NoModifier, chorus->rect().center());

    const auto* program_cue = window.operator_page()->program_status()->findChild<QLabel*>(
        QStringLiteral("program-cue"));
    REQUIRE(program_cue != nullptr);
    REQUIRE(program_cue->text() == QString::fromStdString(song->slides[1].id.value));
}

TEST_CASE("service-order refresh prepares a reusable-content projection") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    const shekinah::domain::Song song{
        shekinah::domain::SongId{"song-a"}, "Goodness", std::nullopt, {}};
    REQUIRE(session.save_song(song));

    shekinah::application::PresentationService presentation;
    shekinah::ui::ServiceOrderCoordinator service_orders{session};
    shekinah::ui::ServiceOrderViewCoordinator view_coordinator{session, presentation};
    shekinah::ui::ServiceOrderRefreshCoordinator refresh_coordinator{
        session, presentation, service_orders, view_coordinator};

    REQUIRE(service_orders.ensure_default_order());
    REQUIRE(service_orders.append(shekinah::domain::ContentRef::song("song-a")));

    const auto projection = refresh_coordinator.refresh();

    REQUIRE(projection.select_first);
    REQUIRE(projection.views.size() == 1);
    REQUIRE(projection.views.front().label == QStringLiteral("Goodness"));
    REQUIRE(presentation.program().mode == shekinah::domain::ProgramMode::clear);
    REQUIRE(!presentation.program().live_cue.has_value());
}

TEST_CASE("project-open service-order refresh resets the presentation session") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    const shekinah::domain::Song song{
        shekinah::domain::SongId{"song-a"},
        "Goodness",
        std::nullopt,
        {shekinah::domain::Slide{
            shekinah::domain::CueId{"cue-a"}, "Verse", {"You are good"}, std::nullopt}}};
    REQUIRE(session.save_song(song));

    shekinah::application::PresentationService presentation;
    presentation.register_song(song);
    shekinah::ui::ServiceOrderCoordinator service_orders{session};
    shekinah::ui::ServiceOrderViewCoordinator view_coordinator{session, presentation};
    shekinah::ui::ServiceOrderRefreshCoordinator refresh_coordinator{
        session, presentation, service_orders, view_coordinator};

    REQUIRE(service_orders.ensure_default_order());
    const auto appended = service_orders.append(shekinah::domain::ContentRef::song("song-a"));
    REQUIRE(appended);
    REQUIRE(presentation.set_service_order({*appended}));
    REQUIRE(presentation.take_live(appended->id, shekinah::domain::CueId{"cue-a"}));
    REQUIRE(presentation.program().mode == shekinah::domain::ProgramMode::cue);

    const auto projection = refresh_coordinator.refresh();

    REQUIRE(projection.select_first);
    REQUIRE(presentation.program().mode == shekinah::domain::ProgramMode::clear);
    REQUIRE_FALSE(presentation.program().live_cue.has_value());
}

TEST_CASE("main window playlist refresh preserves a live Program") {
    ensure_qapplication();
    auto project = TestProject::create();
    const auto source = project.root() / "goodness.txt";
    std::ofstream{source} << "# Goodness\n[Verse]\nYou are good\n";

    shekinah::ui::ShekinahWindow window;
    REQUIRE(window.open_project(project.root() / "Sunday"));
    const auto song = window.import_song_file(source);
    REQUIRE(song);
    window.library_dock()->add_song(*song);
    window.library_dock()->show_songs();
    window.library_dock()->activate_song_row(0);
    window.operator_page()->service_order_widget()->select_row(0);
    window.show();
    QTest::qWait(20);

    auto* cue = window.operator_page()->cue_grid()->findChild<QWidget*>(
        QStringLiteral("cue-%1").arg(QString::fromStdString(song->slides.front().id.value)));
    REQUIRE(cue != nullptr);
    QTest::mouseClick(cue, Qt::LeftButton, Qt::NoModifier, cue->rect().center());
    const auto before = window.audience_output()->program();
    REQUIRE(before.mode == shekinah::domain::ProgramMode::cue);
    REQUIRE(before.live_cue.has_value());

    window.refresh_playlist(shekinah::ui::PlaylistRefreshMode::preserve_program);

    REQUIRE(window.audience_output()->program() == before);
}

TEST_CASE("cue refresh projection preserves empty-selection title semantics") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));

    const shekinah::domain::Song song{
        shekinah::domain::SongId{"song-a"},
        "Goodness",
        std::nullopt,
        {shekinah::domain::Slide{
            shekinah::domain::CueId{"cue-a"}, "Verse", {"You are good"}, std::nullopt}}};
    REQUIRE(session.save_song(song));

    shekinah::ui::CuePresentationCoordinator cue_presentation{session};
    shekinah::ui::CueRefreshCoordinator refresh_coordinator{cue_presentation};

    const auto empty = refresh_coordinator.refresh(std::nullopt);
    REQUIRE(empty.active_presentation_title.has_value());
    REQUIRE(empty.active_presentation_title->isEmpty());
    REQUIRE(empty.views.cues.empty());

    const auto loaded = refresh_coordinator.refresh(
        shekinah::domain::ContentRef::song("song-a"));
    REQUIRE(loaded.active_presentation_title.has_value());
    REQUIRE(*loaded.active_presentation_title == QStringLiteral("Goodness"));
    REQUIRE(loaded.views.cues.size() == 1);
}

TEST_CASE("cue refresh projection loads reusable media cues") {
    auto project = TestProject::create();
    shekinah::storage::ProjectSession session;
    REQUIRE(session.open(project.root() / "Sunday"));
    const auto source = project.root() / "announcement.png";
    std::ofstream{source, std::ios::binary} << "image fixture";
    const auto asset = session.import_asset_file(source);
    REQUIRE(asset);
    REQUIRE(session.save_media(shekinah::domain::MediaCue{
        shekinah::domain::MediaId{"media-a"}, "Welcome", asset->id}));

    shekinah::ui::CuePresentationCoordinator cue_presentation{session};
    shekinah::ui::CueRefreshCoordinator refresh_coordinator{cue_presentation};
    const auto loaded = refresh_coordinator.refresh(
        shekinah::domain::ContentRef::media("media-a"));

    REQUIRE(loaded.active_presentation_title.has_value());
    REQUIRE(*loaded.active_presentation_title == QStringLiteral("Welcome"));
    REQUIRE(loaded.views.cues.size() == 1);
    REQUIRE_FALSE(loaded.views.cues.front().show_text);
}

TEST_CASE("program status projection keeps live cue aligned with selected content") {
    shekinah::application::PresentationService presentation;
    const shekinah::domain::Song first{
        shekinah::domain::SongId{"song-a"},
        "Goodness",
        std::nullopt,
        {shekinah::domain::Slide{
            shekinah::domain::CueId{"cue-a"}, "Verse", {"You are good"}, std::nullopt}}};
    const shekinah::domain::Song second{
        shekinah::domain::SongId{"song-b"},
        "Faithfulness",
        std::nullopt,
        {shekinah::domain::Slide{
            shekinah::domain::CueId{"cue-b"}, "Verse", {"You are faithful"}, std::nullopt}}};
    presentation.register_song(first);
    presentation.register_song(second);

    const std::vector<shekinah::domain::ServiceOrderItem> order{
        {shekinah::domain::ServiceOrderItemId{"item-a"},
         shekinah::domain::ContentRef::song("song-a"),
         0},
        {shekinah::domain::ServiceOrderItemId{"item-b"},
         shekinah::domain::ContentRef::song("song-b"),
         1}};
    REQUIRE(presentation.set_service_order(order));
    REQUIRE(presentation.take_live(order.front().id, shekinah::domain::CueId{"cue-a"}));

    shekinah::ui::ProgramStatusCoordinator coordinator{presentation};
    const auto live = coordinator.project();
    REQUIRE(live.program.mode == shekinah::domain::ProgramMode::cue);
    REQUIRE(live.live_content == shekinah::domain::ContentRef::song("song-a"));
    REQUIRE(live.selected_live_cue == shekinah::domain::CueId{"cue-a"});

    REQUIRE(presentation.select_service_item(order.back().id));
    const auto selected_other = coordinator.project();
    REQUIRE(selected_other.program == live.program);
    REQUIRE(selected_other.live_content == shekinah::domain::ContentRef::song("song-a"));
    REQUIRE_FALSE(selected_other.selected_live_cue.has_value());
}
