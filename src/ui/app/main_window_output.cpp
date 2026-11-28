#include "shekinah/ui/main_window.hpp"

#include "shekinah/media/audience_output.hpp"

#include "audience_output_coordinator.hpp"

namespace shekinah::ui {

media::AudienceOutput* ShekinahWindow::audience_output() {
    return audience_output_services_->ensure();
}

}  // namespace shekinah::ui
