#include "project_feature_services.hpp"

#include "asset_feature_services.hpp"
#include "content_feature_services.hpp"
#include "content_persistence_coordinator.hpp"
#include "library_catalog_coordinator.hpp"
#include "project_lifecycle_coordinator.hpp"
#include "service_order_coordinator.hpp"

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/storage/project_session.hpp"

namespace shekinah::ui {

ProjectFeatureServices::ProjectFeatureServices(
    application::PresentationService& presentation)
    : session_(std::make_unique<storage::ProjectSession>()) {
    content_persistence_ =
        std::make_unique<ContentPersistenceCoordinator>(*session_, presentation);
    assets_ = std::make_unique<AssetFeatureServices>(*session_, *content_persistence_);
    content_ =
        std::make_unique<ContentFeatureServices>(*session_, *assets_, *content_persistence_);
    library_catalog_ =
        std::make_unique<LibraryCatalogCoordinator>(*session_, assets_->catalog());
    service_order_ = std::make_unique<ServiceOrderCoordinator>(*session_);
    lifecycle_ = std::make_unique<ProjectLifecycleCoordinator>(
        *session_, presentation, *service_order_, content_->ids());
}

ProjectFeatureServices::~ProjectFeatureServices() = default;

storage::ProjectSession& ProjectFeatureServices::session() noexcept { return *session_; }

AssetFeatureServices& ProjectFeatureServices::assets() noexcept { return *assets_; }

ContentFeatureServices& ProjectFeatureServices::content() noexcept { return *content_; }

LibraryCatalogCoordinator& ProjectFeatureServices::library_catalog() noexcept {
    return *library_catalog_;
}

ProjectLifecycleCoordinator& ProjectFeatureServices::lifecycle() noexcept { return *lifecycle_; }

ServiceOrderCoordinator& ProjectFeatureServices::service_order() noexcept {
    return *service_order_;
}

}  // namespace shekinah::ui
