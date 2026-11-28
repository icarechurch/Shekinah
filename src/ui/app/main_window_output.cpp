#include "shekinah/ui/main_window.hpp"

#include "shekinah/media/audience_output.hpp"
#include "shekinah/ui/support/app_icon.hpp"

#include "live_output_coordinator.hpp"
#include "operator_feature_services.hpp"

namespace shekinah::ui {

media::AudienceOutput* ShekinahWindow::audience_output() {
    if (!audience_output_) {
        audience_output_ = std::make_unique<media::AudienceOutput>();
        operator_services_->live_output().set_audience_output(audience_output_.get());
        audience_output_->setWindowIcon(app_icon());
        audience_output_->present(presentation_.program());
        present_live_media();
    }
    return audience_output_.get();
}

}  // namespace shekinah::ui
