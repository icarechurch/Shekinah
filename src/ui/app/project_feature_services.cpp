#include "project_feature_services.hpp"

#include "asset_feature_services.hpp"
#include "content_feature_services.hpp"
#include "content_persistence_coordinator.hpp"
#include "project_operations_services.hpp"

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
    operations_ = std::make_unique<ProjectOperationsServices>(
        *session_, presentation, assets_->catalog(), content_->ids());
}

ProjectFeatureServices::~ProjectFeatureServices() = default;

storage::ProjectSession& ProjectFeatureServices::session() noexcept { return *session_; }

AssetFeatureServices& ProjectFeatureServices::assets() noexcept { return *assets_; }

ContentFeatureServices& ProjectFeatureServices::content() noexcept { return *content_; }

ProjectOperationsServices& ProjectFeatureServices::operations() noexcept { return *operations_; }

}  // namespace shekinah::ui
