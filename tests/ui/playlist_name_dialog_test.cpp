#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

#include "shekinah/ui/playlist_name_dialog.hpp"

#include <optional>

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_playlist_name_dialog_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("playlist name dialog focuses its title field and validates names") {
    ensure_qapplication();
    shekinah::ui::PlaylistNameDialog dialog;
    dialog.show();
    QTest::qWait(20);

    auto* title = dialog.findChild<QLineEdit*>(QStringLiteral("playlist-name"));
    auto* error = dialog.findChild<QLabel*>(QStringLiteral("playlist-name-error"));
    auto* buttons = dialog.findChild<QDialogButtonBox*>(QStringLiteral("playlist-name-buttons"));
    REQUIRE(title != nullptr);
    REQUIRE(error != nullptr);
    REQUIRE(buttons != nullptr);
    REQUIRE(title->hasFocus());

    buttons->button(QDialogButtonBox::Save)->click();
    REQUIRE(dialog.result() == QDialog::Rejected);
    REQUIRE(error->isVisible());
    REQUIRE(error->text().contains(QStringLiteral("required"), Qt::CaseInsensitive));

    dialog.set_title(QStringLiteral("Morning Service"));
    dialog.set_validator([](QString value) -> std::optional<QString> {
        if (value.compare(QStringLiteral("Morning Service"), Qt::CaseInsensitive) == 0) {
            return QStringLiteral("A playlist with this name already exists.");
        }
        return std::nullopt;
    });
    buttons->button(QDialogButtonBox::Save)->click();
    REQUIRE(dialog.result() == QDialog::Rejected);
    REQUIRE(error->text().contains(QStringLiteral("already exists"), Qt::CaseInsensitive));

    dialog.set_title(QStringLiteral("Evening Service"));
    buttons->button(QDialogButtonBox::Save)->click();
    REQUIRE(dialog.result() == QDialog::Accepted);
    REQUIRE(dialog.title() == QStringLiteral("Evening Service"));
}
