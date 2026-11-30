#include "shekinah/ui/main_window.hpp"

#include "shekinah/ui/support/theme.hpp"
#include "audience_output_coordinator.hpp"

#include <QAction>
#include <QActionGroup>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>

#include <algorithm>
#include <array>

namespace {

struct LyricsTransitionOption {
    const char* key;
    const char* label;
    shekinah::media::TransitionType type;
};

constexpr std::array<LyricsTransitionOption, 9> kLyricsTransitions{{
    {"none", "None / Instant Cut", shekinah::media::TransitionType::instant_cut},
    {"fade", "Fade", shekinah::media::TransitionType::fade},
    {"crossfade", "Crossfade", shekinah::media::TransitionType::crossfade},
    {"slide-left", "Slide Left", shekinah::media::TransitionType::slide_left},
    {"slide-right", "Slide Right", shekinah::media::TransitionType::slide_right},
    {"slide-up", "Slide Up", shekinah::media::TransitionType::slide_up},
    {"slide-down", "Slide Down", shekinah::media::TransitionType::slide_down},
    {"scale-in", "Scale In", shekinah::media::TransitionType::scale_in},
    {"scale-out", "Scale Out", shekinah::media::TransitionType::scale_out},
}};

constexpr auto kTransitionTypeKey = "presentation/lyrics-transition-type";
constexpr auto kTransitionDurationKey = "presentation/lyrics-transition-duration-ms";
constexpr auto kPerformanceModeKey = "performance/mode";

}  // namespace

namespace shekinah::ui {

void ShekinahWindow::configure_view_menu() {
    QSettings settings;
    const int stored_type = settings.value(kTransitionTypeKey, 0).toInt();
    if (stored_type >= 0 && stored_type < static_cast<int>(kLyricsTransitions.size())) {
        lyrics_transition_.type = kLyricsTransitions[static_cast<std::size_t>(stored_type)].type;
    }
    const int stored_duration = settings.value(kTransitionDurationKey, 350).toInt();
    lyrics_transition_.duration = std::chrono::milliseconds{
        std::clamp(stored_duration, 0, 2000)};
    if (lyrics_transition_.type == media::TransitionType::instant_cut) {
        lyrics_transition_.duration = std::chrono::milliseconds{0};
    }
    performance_profile_ = settings.value(kPerformanceModeKey, 0).toInt() == 1
        ? media::PerformanceProfile::low_resource_profile()
        : media::PerformanceProfile::balanced_profile();
    audience_output_services_->set_lyrics_transition(lyrics_transition_);
    audience_output_services_->set_performance_profile(performance_profile_);

    auto* view_menu = menuBar()->addMenu(QStringLiteral("View"));
    view_menu->setObjectName(QStringLiteral("view-menu"));
    auto* theme_menu = view_menu->addMenu(QStringLiteral("Theme"));
    theme_menu->setObjectName(QStringLiteral("theme-menu"));
    theme_actions_ = new QActionGroup{this};
    theme_actions_->setExclusive(true);
    for (const auto& info : ThemeManager::available_themes()) {
        auto* action = theme_menu->addAction(info.label);
        action->setObjectName(QStringLiteral("theme-%1").arg(info.key));
        action->setCheckable(true);
        action->setData(static_cast<int>(info.id));
        action->setStatusTip(info.description);
        theme_actions_->addAction(action);
        QObject::connect(action, &QAction::triggered, this, [this, id = info.id] {
            set_theme(id);
        });
        if (info.id == ThemeId::system) {
            theme_menu->addSeparator();
        }
    }

    auto* lyrics_menu = view_menu->addMenu(QStringLiteral("Lyrics Transition"));
    lyrics_menu->setObjectName(QStringLiteral("lyrics-transition-menu"));
    auto* lyrics_actions = new QActionGroup{this};
    lyrics_actions->setExclusive(true);
    for (std::size_t index = 0; index < kLyricsTransitions.size(); ++index) {
        const auto& option = kLyricsTransitions[index];
        auto* action = lyrics_menu->addAction(QString::fromLatin1(option.label));
        action->setObjectName(QStringLiteral("lyrics-transition-%1").arg(option.key));
        action->setCheckable(true);
        action->setChecked(option.type == lyrics_transition_.type);
        lyrics_actions->addAction(action);
        QObject::connect(action, &QAction::triggered, this, [this, type = option.type] {
            set_lyrics_transition_type(type);
        });
    }
    lyrics_menu->addSeparator();
    auto* duration_action = lyrics_menu->addAction(QStringLiteral("Set Duration..."));
    duration_action->setObjectName(QStringLiteral("lyrics-transition-duration"));
    QObject::connect(duration_action, &QAction::triggered, this, [this] {
        bool accepted = false;
        const int duration = QInputDialog::getInt(
            this,
            QStringLiteral("Lyrics Transition Duration"),
            QStringLiteral("Duration (milliseconds):"),
            static_cast<int>(lyrics_transition_.duration.count()),
            0,
            2000,
            25,
            &accepted);
        if (accepted) {
            set_lyrics_transition_duration(std::chrono::milliseconds{duration});
        }
    });

    auto* performance_menu = view_menu->addMenu(QStringLiteral("Performance Mode"));
    performance_menu->setObjectName(QStringLiteral("performance-mode-menu"));
    auto* performance_actions = new QActionGroup{this};
    performance_actions->setExclusive(true);
    const auto add_performance_action = [&](
        const QString& label, const QString& object_name, media::PerformanceMode mode) {
        auto* action = performance_menu->addAction(label);
        action->setObjectName(object_name);
        action->setCheckable(true);
        action->setChecked(performance_profile_.mode == mode);
        performance_actions->addAction(action);
        QObject::connect(action, &QAction::triggered, this, [this, mode] {
            set_performance_mode(mode);
        });
    };
    add_performance_action(
        QStringLiteral("Balanced"), QStringLiteral("performance-balanced"),
        media::PerformanceMode::balanced);
    add_performance_action(
        QStringLiteral("Low Resource"), QStringLiteral("performance-low-resource"),
        media::PerformanceMode::low_resource);
}

void ShekinahWindow::set_lyrics_transition_type(media::TransitionType type) {
    lyrics_transition_.type = type;
    if (type == media::TransitionType::instant_cut) {
        lyrics_transition_.duration = std::chrono::milliseconds{0};
    } else if (lyrics_transition_.duration.count() <= 0) {
        lyrics_transition_.duration = std::chrono::milliseconds{350};
    }
    QSettings settings;
    settings.setValue(
        kTransitionTypeKey,
        static_cast<int>(std::distance(
            kLyricsTransitions.begin(),
            std::find_if(kLyricsTransitions.begin(), kLyricsTransitions.end(),
                         [type](const auto& option) { return option.type == type; }))));
    settings.setValue(kTransitionDurationKey, lyrics_transition_.duration.count());
    audience_output_services_->set_lyrics_transition(lyrics_transition_);
}

void ShekinahWindow::set_lyrics_transition_duration(std::chrono::milliseconds duration) {
    lyrics_transition_.duration = std::chrono::milliseconds{
        std::clamp(duration.count(), 0LL, 2000LL)};
    QSettings settings;
    settings.setValue(kTransitionDurationKey, lyrics_transition_.duration.count());
    audience_output_services_->set_lyrics_transition(lyrics_transition_);
}

void ShekinahWindow::set_performance_mode(media::PerformanceMode mode) {
    performance_profile_ = mode == media::PerformanceMode::low_resource
        ? media::PerformanceProfile::low_resource_profile()
        : media::PerformanceProfile::balanced_profile();
    QSettings settings;
    settings.setValue(kPerformanceModeKey, mode == media::PerformanceMode::low_resource ? 1 : 0);
    audience_output_services_->set_performance_profile(performance_profile_);
}

}  // namespace shekinah::ui
