#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QComboBox>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>

#include "shekinah/ui/inspector_dialog.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"

using namespace shekinah::domain;
using namespace shekinah::ui;

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_inspector_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("right-click context menu includes Inspector and per-slide actions") {
    ensure_qapplication();
    OperatorPage page;
    auto* menu = page.create_context_menu(CueId{"bridge-1"});
    REQUIRE(menu != nullptr);
    REQUIRE(menu->actions().size() == 5);
    REQUIRE(menu->actions()[0]->text() == QStringLiteral("Open Inspector"));
    REQUIRE(menu->actions()[1]->text() == QStringLiteral("Edit slide"));
    REQUIRE(menu->actions()[2]->text() == QStringLiteral("Set background"));
    REQUIRE(menu->actions()[3]->text() == QStringLiteral("Duplicate"));
    REQUIRE(menu->actions()[4]->text() == QStringLiteral("Delete"));
    menu->deleteLater();
}

TEST_CASE("Set background dispatches the selected cue to the operator boundary") {
    ensure_qapplication();
    OperatorPage page;
    CueId requested;
    page.set_background_handler([&requested](CueId cue) { requested = std::move(cue); });
    auto* menu = page.create_context_menu(CueId{"bridge-1"});

    menu->actions()[2]->trigger();

    REQUIRE(requested == CueId{"bridge-1"});
    menu->deleteLater();
}

TEST_CASE("right-click context menu exposes removal for a slide asset") {
    ensure_qapplication();
    OperatorPage page;
    CueId requested;
    page.set_cue_asset_name_handler([](CueId) { return QStringLiteral("worship.webp"); });
    page.set_remove_asset_handler([&requested](CueId cue) { requested = std::move(cue); });
    auto* menu = page.create_context_menu(CueId{"bridge-1"});

    REQUIRE(menu->actions().size() == 6);
    REQUIRE(menu->actions()[3]->text() == QStringLiteral("Remove asset worship.webp"));
    menu->actions()[3]->trigger();

    REQUIRE(requested == CueId{"bridge-1"});
    menu->deleteLater();
}

TEST_CASE("Inspector is a non-live floating popup") {
    ensure_qapplication();
    InspectorDialog dialog;
    dialog.show_inspector(ContentRef::song("song-a"), CueId{"bridge-1"});
    REQUIRE(dialog.isVisible());
    REQUIRE(dialog.windowModality() == Qt::NonModal);
    REQUIRE((dialog.windowFlags() & Qt::Tool) != 0);
    REQUIRE(dialog.requested_cue().value == "bridge-1");
    dialog.close();
    REQUIRE_FALSE(dialog.isVisible());
}

TEST_CASE("Inspector saves a slide draft and closes the popup") {
    ensure_qapplication();
    InspectorDialog dialog;
    bool save_called = false;
    shekinah::domain::CueId saved_cue;
    std::string saved_section;
    std::vector<std::string> saved_lines;
    shekinah::domain::FitMode saved_fit = shekinah::domain::FitMode::contain;
    std::optional<LyricsTransition> saved_transition;
    SlideTextStyle saved_style;
    dialog.set_save_handler([&](shekinah::domain::CueId cue,
                                std::string section,
                                std::vector<std::string> lines,
                                shekinah::domain::FitMode fit,
                                std::optional<LyricsTransition> transition,
                                SlideTextStyle style) {
        save_called = true;
        saved_cue = std::move(cue);
        saved_section = std::move(section);
        saved_lines = std::move(lines);
        saved_fit = fit;
        saved_transition = std::move(transition);
        saved_style = std::move(style);
    });
    dialog.show_slide(ContentRef::song("song-a"),
                      CueId{"slide-1"},
                      "Verse 1",
                      {"First line", "Second line"},
                      FitMode::cover);

    auto* preview = dialog.findChild<QWidget*>(QStringLiteral("inspector-slide-preview"));
    REQUIRE(preview != nullptr);
    REQUIRE(preview->property("slide-text").toString() ==
            QStringLiteral("First line\nSecond line"));

    dialog.findChild<QLineEdit*>(QStringLiteral("inspector-section"))->setText(QStringLiteral("Bridge"));
    dialog.findChild<QPlainTextEdit*>(QStringLiteral("inspector-lyrics"))->setPlainText(
        QStringLiteral("Bridge line 1\nBridge line 2"));
    REQUIRE(preview->property("slide-text").toString() ==
            QStringLiteral("Bridge line 1\nBridge line 2"));
    REQUIRE_FALSE(save_called);
    auto* fit = dialog.findChild<QComboBox*>(QStringLiteral("inspector-fit-mode"));
    REQUIRE(fit != nullptr);
    fit->setCurrentText(QStringLiteral("Contain"));
    auto* transition =
        dialog.findChild<QComboBox*>(QStringLiteral("inspector-lyrics-transition"));
    REQUIRE(transition != nullptr);
    transition->setCurrentText(QStringLiteral("Slide right"));
    dialog.findChild<QSpinBox*>(QStringLiteral("inspector-lyrics-transition-duration"))
        ->setValue(275);
    dialog.findChild<QSpinBox*>(QStringLiteral("inspector-font-size"))->setValue(72);
    dialog.findChild<QCheckBox*>(QStringLiteral("inspector-bold"))->setChecked(false);
    dialog.findChild<QCheckBox*>(QStringLiteral("inspector-italic"))->setChecked(true);
    dialog.findChild<QComboBox*>(QStringLiteral("inspector-text-alignment"))
        ->setCurrentText(QStringLiteral("Right"));
    auto* buttons = dialog.findChild<QDialogButtonBox*>(QStringLiteral("inspector-buttons"));
    REQUIRE(buttons != nullptr);
    buttons->button(QDialogButtonBox::Save)->click();

    REQUIRE(saved_cue == CueId{"slide-1"});
    REQUIRE(saved_section == "Bridge");
    REQUIRE(saved_lines == std::vector<std::string>{"Bridge line 1", "Bridge line 2"});
    REQUIRE(saved_fit == FitMode::contain);
    const LyricsTransition expected_transition{LyricsTransitionType::slide_right, 275};
    REQUIRE(saved_transition == expected_transition);
    REQUIRE(saved_style.font_size_px == 72);
    REQUIRE_FALSE(saved_style.bold);
    REQUIRE(saved_style.italic);
    REQUIRE(saved_style.alignment == SlideTextAlignment::right);
    REQUIRE_FALSE(saved_style.font_family.empty());
    REQUIRE(save_called);
    REQUIRE_FALSE(dialog.isVisible());
}

TEST_CASE("Inspector validates Sermon slides as read-only") {
    ensure_qapplication();
    InspectorDialog dialog;
    bool saved = false;
    dialog.set_save_handler([&](CueId,
                                std::string,
                                std::vector<std::string>,
                                FitMode,
                                std::optional<LyricsTransition>,
                                SlideTextStyle) { saved = true; });
    dialog.show_slide(ContentRef::sermon("sermon-a"),
                      CueId{"slide-1"},
                      "Sermon slide",
                      {"Imported image"},
                      FitMode::cover);

    auto* buttons = dialog.findChild<QDialogButtonBox*>(QStringLiteral("inspector-buttons"));
    auto* validation = dialog.findChild<QLabel*>(QStringLiteral("inspector-validation"));
    REQUIRE(buttons != nullptr);
    REQUIRE(validation != nullptr);
    REQUIRE_FALSE(buttons->button(QDialogButtonBox::Save)->isEnabled());
    REQUIRE(validation->isVisible());
    REQUIRE(validation->text().contains(QStringLiteral("read-only"), Qt::CaseInsensitive));

    buttons->button(QDialogButtonBox::Save)->click();
    REQUIRE_FALSE(saved);
}
