#include <QApplication>
#include <QSettings>
#include <QStandardPaths>

#include <filesystem>

#include "shekinah/ui/main_window.hpp"
#include "shekinah/ui/support/app_icon.hpp"
#include "shekinah/ui/support/theme.hpp"

namespace {

std::filesystem::path path_from_qt(const QString& path) {
    return std::filesystem::path{path.toStdString()};
}

bool path_exists(const std::filesystem::path& path) {
    std::error_code error;
    return std::filesystem::exists(path, error);
}

std::filesystem::path default_project_root(const std::filesystem::path& legacy_data_root) {
    const auto data_root =
        path_from_qt(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)) /
        "Shekinah";
    const auto project_root = data_root / "projects" / "default";

    // Older builds used AppDataLocation, which included the executable-derived application
    // name. Keep opening that project instead of creating a new empty database after an
    // application update.
    const auto legacy_project_root = legacy_data_root / "projects" / "default";
    if (!path_exists(project_root / "shekinah.sqlite") &&
        path_exists(legacy_project_root / "shekinah.sqlite")) {
        return legacy_project_root;
    }

    return project_root;
}

}  // namespace

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    const auto legacy_data_root =
        path_from_qt(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    application.setOrganizationName(QStringLiteral("Shekinah"));
    application.setApplicationName(QStringLiteral("Shekinah"));
    application.setWindowIcon(shekinah::ui::app_icon());
    QSettings settings{QStringLiteral("Shekinah"), QStringLiteral("Shekinah")};
    shekinah::ui::ThemeManager::instance().load_from_settings(settings);
    QObject::connect(&shekinah::ui::ThemeManager::instance(),
                     &shekinah::ui::ThemeManager::theme_changed,
                     &application,
                     [&settings](shekinah::ui::ThemeId) {
                         shekinah::ui::ThemeManager::instance().save_to_settings(settings);
                     });

    shekinah::ui::ShekinahWindow window;
    const auto project_root = default_project_root(legacy_data_root);
    window.open_project(project_root);
    window.show();
    return application.exec();
}
