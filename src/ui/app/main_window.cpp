#include "shekinah/ui/main_window.hpp"

#include "shekinah/media/audience_output.hpp"
#include "shekinah/media/media_cache.hpp"
#include "shekinah/media/memory_diagnostics.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/support/app_icon.hpp"
#include "audience_output_coordinator.hpp"
#include "stage_output_coordinator.hpp"
#include "operator_feature_services.hpp"
#include "project_feature_services.hpp"
#include "project_operations_services.hpp"
#include "window_resource_services.hpp"
#include "shekinah/remote/remote_control_server.hpp"
#include "shekinah/storage/project_session.hpp"

#include <QTimer>

namespace shekinah::ui {

ShekinahWindow::ShekinahWindow(QWidget* parent) : QMainWindow(parent) {
    setObjectName(QStringLiteral("shekinah-window"));
    setWindowTitle(QStringLiteral("Shekinah"));
    setWindowIcon(app_icon());
    setMinimumSize(640, 480);
    resize(1280, 720);

    project_services_ = std::make_unique<ProjectFeatureServices>(presentation_);
    operator_page_ = new OperatorPage{this};
    operator_services_ = std::make_unique<OperatorFeatureServices>(
        project_services_->session(), project_services_->operations().playlists(),
        presentation_, *operator_page_);
    audience_output_services_ = std::make_unique<AudienceOutputCoordinator>(
        operator_services_->live_output(), presentation_);
    stage_output_services_ = std::make_unique<StageOutputCoordinator>();
    stage_output_services_->set_timer_change_handler([this](domain::StageTimer timer) {
        if (project_open()) {
            project_services_->session().save_stage_timer(timer);
        }
    });
    audience_output_services_->set_present_live_media_callback(
        [this] { present_live_media(); });
    resource_services_ = std::make_unique<WindowResourceServices>(*operator_page_);
    remote_server_ = std::make_unique<remote::RemoteControlServer>(this);
    resource_timer_ = new QTimer{this};
    resource_timer_->setInterval(1000);
    QObject::connect(resource_timer_, &QTimer::timeout, this, [this] {
        sample_memory_usage(media::MemoryDiagnostics::working_set_bytes());
    });
    resource_timer_->start();

    setCentralWidget(operator_page_);
    configure_operator();
    library_dock_ = new LibraryDockWidget{this};
    resource_services_->set_purge_callback([this] {
        media::purge_shared_slide_image_cache();
        if (library_dock_ != nullptr) {
            library_dock_->purge_non_live_caches();
        }
    });
    addDockWidget(Qt::BottomDockWidgetArea, library_dock_);
    configure_feature_handlers();
    library_dock_->setMinimumHeight(120);
    library_dock_->show();
    resizeDocks({library_dock_}, {190}, Qt::Vertical);
    configure_window_actions();

    apply_theme();
    sync_theme_actions();
    QObject::connect(&ThemeManager::instance(), &ThemeManager::theme_changed, this,
                     [this](ThemeId) {
                         apply_theme();
                         sync_theme_actions();
                     });
}

ShekinahWindow::~ShekinahWindow() = default;

}  // namespace shekinah::ui
