#include "shekinah/ui/main_window.hpp"

#include "shekinah/media/audience_output.hpp"
#include "shekinah/media/memory_diagnostics.hpp"
#include "shekinah/ui/library_dock_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/support/app_icon.hpp"
#include "asset_catalog_coordinator.hpp"
#include "asset_import_coordinator.hpp"
#include "asset_slide_insertion_coordinator.hpp"
#include "content_id_allocator.hpp"
#include "content_persistence_coordinator.hpp"
#include "cue_presentation_coordinator.hpp"
#include "cue_refresh_coordinator.hpp"
#include "library_catalog_coordinator.hpp"
#include "main_window_live_media.hpp"
#include "live_output_coordinator.hpp"
#include "operator_page_projection_coordinator.hpp"
#include "presentation_control_coordinator.hpp"
#include "program_status_coordinator.hpp"
#include "project_lifecycle_coordinator.hpp"
#include "service_order_coordinator.hpp"
#include "service_order_refresh_coordinator.hpp"
#include "service_order_view_coordinator.hpp"
#include "sermon_authoring_coordinator.hpp"
#include "sermon_import_coordinator.hpp"
#include "song_authoring_coordinator.hpp"
#include "song_asset_coordinator.hpp"
#include "song_import_coordinator.hpp"
#include "slide_mutation_coordinator.hpp"
#include "slide_inspection_coordinator.hpp"
#include "window_resource_coordinator.hpp"

#include <QTimer>

namespace shekinah::ui {

ShekinahWindow::ShekinahWindow(QWidget* parent) : QMainWindow(parent) {
    setObjectName(QStringLiteral("shekinah-window"));
    setWindowTitle(QStringLiteral("Shekinah"));
    setWindowIcon(app_icon());
    resize(1280, 720);

    resource_coordinator_ = std::make_unique<WindowResourceCoordinator>();
    content_id_allocator_ = std::make_unique<ContentIdAllocator>(session_);
    asset_catalog_coordinator_ = std::make_unique<AssetCatalogCoordinator>(session_);
    asset_import_coordinator_ = std::make_unique<AssetImportCoordinator>(session_);
    sermon_import_coordinator_ = std::make_unique<SermonImportCoordinator>(session_);
    content_persistence_coordinator_ =
        std::make_unique<ContentPersistenceCoordinator>(session_, presentation_);
    sermon_authoring_coordinator_ = std::make_unique<SermonAuthoringCoordinator>(
        session_, *asset_import_coordinator_, *content_persistence_coordinator_);
    song_authoring_coordinator_ =
        std::make_unique<SongAuthoringCoordinator>(session_, *content_persistence_coordinator_);
    song_import_coordinator_ =
        std::make_unique<SongImportCoordinator>(session_, *content_persistence_coordinator_);
    asset_slide_insertion_coordinator_ = std::make_unique<AssetSlideInsertionCoordinator>(
        session_, *content_persistence_coordinator_);
    song_asset_coordinator_ =
        std::make_unique<SongAssetCoordinator>(session_, *content_persistence_coordinator_);
    slide_mutation_coordinator_ =
        std::make_unique<SlideMutationCoordinator>(session_, *content_persistence_coordinator_);
    slide_inspection_coordinator_ =
        std::make_unique<SlideInspectionCoordinator>(session_, *content_persistence_coordinator_);
    cue_presentation_coordinator_ = std::make_unique<CuePresentationCoordinator>(session_);
    cue_refresh_coordinator_ =
        std::make_unique<CueRefreshCoordinator>(*cue_presentation_coordinator_);
    program_status_coordinator_ =
        std::make_unique<ProgramStatusCoordinator>(presentation_);
    presentation_control_coordinator_ =
        std::make_unique<PresentationControlCoordinator>(presentation_);
    live_media_coordinator_ =
        std::make_unique<main_window_internal::LiveMediaCoordinator>(session_);
    library_catalog_coordinator_ = std::make_unique<LibraryCatalogCoordinator>(
        session_, *asset_catalog_coordinator_);
    service_order_coordinator_ = std::make_unique<ServiceOrderCoordinator>(session_);
    project_lifecycle_coordinator_ = std::make_unique<ProjectLifecycleCoordinator>(
        session_, presentation_, *service_order_coordinator_, *content_id_allocator_);
    service_order_view_coordinator_ =
        std::make_unique<ServiceOrderViewCoordinator>(session_, presentation_);
    service_order_refresh_coordinator_ = std::make_unique<ServiceOrderRefreshCoordinator>(
        session_, presentation_, *service_order_coordinator_, *service_order_view_coordinator_);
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
