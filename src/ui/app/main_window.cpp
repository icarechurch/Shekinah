#include "shekinah/ui/main_window.hpp"

#include "shekinah/media/audience_output.hpp"
#include "shekinah/media/memory_diagnostics.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/support/app_icon.hpp"
#include "cue_presentation_coordinator.hpp"
#include "cue_refresh_coordinator.hpp"
#include "main_window_live_media.hpp"
#include "live_output_coordinator.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "presentation_control_coordinator.hpp"
#include "program_status_coordinator.hpp"
#include "project_feature_services.hpp"
#include "service_order_refresh_coordinator.hpp"
#include "service_order_view_coordinator.hpp"
#include "window_resource_coordinator.hpp"

#include <QTimer>

namespace shekinah::ui {

ShekinahWindow::ShekinahWindow(QWidget* parent) : QMainWindow(parent) {
    setObjectName(QStringLiteral("shekinah-window"));
    setWindowTitle(QStringLiteral("Shekinah"));
    setWindowIcon(app_icon());
    resize(1280, 720);

    project_services_ = std::make_unique<ProjectFeatureServices>(presentation_);
    resource_coordinator_ = std::make_unique<WindowResourceCoordinator>();
    cue_presentation_coordinator_ =
        std::make_unique<CuePresentationCoordinator>(project_services_->session());
    cue_refresh_coordinator_ =
        std::make_unique<CueRefreshCoordinator>(*cue_presentation_coordinator_);
    program_status_coordinator_ =
        std::make_unique<ProgramStatusCoordinator>(presentation_);
    presentation_control_coordinator_ =
        std::make_unique<PresentationControlCoordinator>(presentation_);
    live_media_coordinator_ =
        std::make_unique<main_window_internal::LiveMediaCoordinator>(project_services_->session());
    service_order_view_coordinator_ =
        std::make_unique<ServiceOrderViewCoordinator>(project_services_->session(), presentation_);
    service_order_refresh_coordinator_ = std::make_unique<ServiceOrderRefreshCoordinator>(
        project_services_->session(), presentation_, project_services_->service_order(),
        *service_order_view_coordinator_);
    resource_timer_ = new QTimer{this};
    resource_timer_->setInterval(1000);
    QObject::connect(resource_timer_, &QTimer::timeout, this, [this] {
        sample_memory_usage(media::MemoryDiagnostics::working_set_bytes());
    });
    resource_timer_->start();

    operator_page_ = new OperatorPage{this};
    live_output_coordinator_ =
        std::make_unique<main_window_internal::LiveOutputCoordinator>(*operator_page_);
    operator_page_projection_coordinator_ =
        std::make_unique<OperatorPageProjectionCoordinator>(*operator_page_);
    setCentralWidget(operator_page_);
    configure_operator();
    library_dock_ = new LibraryDockWidget{this};
    resource_coordinator_->set_purge_callback([this] {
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
