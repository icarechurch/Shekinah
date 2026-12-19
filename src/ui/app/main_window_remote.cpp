#include "shekinah/ui/main_window.hpp"

#include "operator_feature_services.hpp"
#include "presentation_control_coordinator.hpp"
#include "shekinah/remote/remote_control_server.hpp"
#include "shekinah/ui/cue_grid_widget.hpp"
#include "shekinah/ui/operator_page.hpp"
#include "shekinah/ui/program_status_widget.hpp"
#include "shekinah/ui/service_order_view.hpp"
#include "shekinah/ui/service_order_widget.hpp"

#include <QAction>
#include <QBuffer>
#include <QImage>
#include <QIODevice>
#include <QMessageBox>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QStringList>

#include <algorithm>
#include <utility>

namespace shekinah::ui {
namespace {

std::string content_kind(const domain::ContentRef& content) {
    switch (content.kind) {
        case domain::ContentKind::song:
            return "song";
        case domain::ContentKind::sermon:
            return "sermon";
        case domain::ContentKind::media:
            return "media";
    }
    return "unknown";
}

std::string content_id(const domain::ContentRef& content) {
    return std::visit([](const auto& id) { return id.value; }, content.id);
}

std::string program_mode(domain::ProgramMode mode) {
    switch (mode) {
        case domain::ProgramMode::cue:
            return "cue";
        case domain::ProgramMode::clear:
            return "clear";
        case domain::ProgramMode::black:
            return "black";
    }
    return "clear";
}

}  // namespace

void ShekinahWindow::configure_remote_control_menu() {
    auto* menu = menuBar()->addMenu(QStringLiteral("Remote Control"));
    auto* start = menu->addAction(QStringLiteral("Start Local Server"));
    start->setObjectName(QStringLiteral("remote-control-start"));
    QObject::connect(start, &QAction::triggered, this, [this] { start_remote_control(); });

    auto* start_lan = menu->addAction(QStringLiteral("Start LAN Server"));
    start_lan->setObjectName(QStringLiteral("remote-control-start-lan"));
    QObject::connect(start_lan, &QAction::triggered, this,
                     [this] { start_remote_control(true); });

    auto* stop = menu->addAction(QStringLiteral("Stop Server"));
    stop->setObjectName(QStringLiteral("remote-control-stop"));
    QObject::connect(stop, &QAction::triggered, this, [this] { stop_remote_control(); });

    menu->addSeparator();
    auto* pairing = menu->addAction(QStringLiteral("Show Pairing Token"));
    pairing->setObjectName(QStringLiteral("remote-control-pairing"));
    QObject::connect(pairing, &QAction::triggered, this, [this] { show_remote_pairing(); });
}

void ShekinahWindow::start_remote_control(bool lan_enabled) {
    if (remote_server_->is_running()) {
        if (lan_enabled != remote_server_lan_enabled_) {
            statusBar()->showMessage(
                QStringLiteral("Stop the current remote server before changing its listener mode"),
                5000);
            return;
        }
        show_remote_pairing();
        return;
    }
    remote::RemoteServerOptions options;
    if (lan_enabled) {
        options.bind_addresses = remote::RemoteControlServer::recommended_bind_addresses();
        if (options.bind_addresses.size() <= 1) {
            statusBar()->showMessage(
                QStringLiteral("No private IPv4 network address is available for LAN remote control"),
                5000);
            return;
        }
    }
    const auto started = remote_server_->start(
        std::move(options),
        [this] { return remote_snapshot(); },
        [this](const remote::RemoteCommand& command) {
            return execute_remote_command(command);
        },
        [this] {
            auto* status = operator_page_ != nullptr ? operator_page_->program_status() : nullptr;
            if (status == nullptr) {
                return QByteArray{};
            }
            const auto frame = status->render_program_preview(QSize{640, 360});
            if (frame.isNull()) {
                return QByteArray{};
            }
            QByteArray png;
            QBuffer buffer{&png};
            if (!buffer.open(QIODevice::WriteOnly) || !frame.save(&buffer, "PNG")) {
                return QByteArray{};
            }
            return png;
        });
    if (!started) {
        statusBar()->showMessage(QString::fromStdString(started.error().message), 5000);
        return;
    }
    remote_server_lan_enabled_ = lan_enabled;
    if (lan_enabled) {
        QStringList addresses;
        for (const auto& address : remote_server_->listen_addresses()) {
            addresses.push_back(address.toString());
        }
        statusBar()->showMessage(
            QStringLiteral("Remote control listening on LAN: %1").arg(addresses.join(", ")),
            5000);
    } else {
        statusBar()->showMessage(
            QStringLiteral("Remote control listening on localhost:%1").arg(remote_server_->port()),
            5000);
    }
}

void ShekinahWindow::stop_remote_control() {
    if (!remote_server_->is_running()) {
        statusBar()->showMessage(QStringLiteral("Remote control is not running"), 3000);
        return;
    }
    remote_server_->stop();
    remote_server_lan_enabled_ = false;
    statusBar()->showMessage(QStringLiteral("Remote control stopped"), 3000);
}

void ShekinahWindow::show_remote_pairing() {
    if (!remote_server_->is_running()) {
        statusBar()->showMessage(QStringLiteral("Start the remote server first"), 3000);
        return;
    }
    QStringList addresses;
    for (const auto& address : remote_server_->listen_addresses()) {
        if (remote_server_lan_enabled_ && address.isLoopback()) {
            continue;
        }
        addresses.push_back(QStringLiteral("http://%1:%2")
                                .arg(address.toString())
                                .arg(remote_server_->port()));
    }
    const auto listener_mode = remote_server_lan_enabled_
                                   ? QStringLiteral("LAN-enabled (private IPv4 addresses)")
                                   : QStringLiteral("Local-only (this computer)");
    QMessageBox::information(
        this,
        QStringLiteral("Remote Control Pairing"),
        QStringLiteral("Listener mode: %1\n\n"
                       "Use one of these addresses in Shekinah Remote:\n\n"
                       "%2\n\n"
                       "Bearer token:\n%3")
            .arg(listener_mode)
            .arg(addresses.join('\n'))
            .arg(remote_server_->token()));
}

remote::RemoteControlSnapshot ShekinahWindow::remote_snapshot() const {
    remote::RemoteControlSnapshot snapshot;
    snapshot.revision = remote_revision_;
    snapshot.project_open = project_open();
    if (snapshot.project_open) {
        snapshot.project_title = project_root().filename().string();
    }
    if (operator_page_ != nullptr && operator_page_->service_order_widget() != nullptr) {
        const auto* service_order = operator_page_->service_order_widget();
        if (const auto active = service_order->active_playlist(); active.has_value()) {
            snapshot.active_playlist_id = active->value;
        }
        for (const auto& view : service_order->items()) {
            snapshot.service_order.push_back({
                view.item.id.value,
                view.label.toStdString(),
                content_kind(view.item.content),
                content_id(view.item.content),
                view.slide_count,
                view.is_live,
            });
        }
    }
    if (operator_page_ != nullptr && operator_page_->cue_grid() != nullptr) {
        for (const auto& cue : operator_page_->cue_grid()->cues()) {
            snapshot.selected_item_cues.push_back({
                cue.id.value,
                (cue.footer_label.isEmpty() ? cue.section : cue.footer_label).toStdString(),
                cue.summary.toStdString(),
                cue.number,
            });
        }
    }
    if (operator_page_ != nullptr && operator_page_->program_status() != nullptr) {
        snapshot.program_preview_revision =
            operator_page_->program_status()->program_preview_revision();
    }
    if (const auto selected = presentation_.selected_item(); selected.has_value()) {
        snapshot.selected_item_id = selected->id.value;
    }
    if (operator_services_ != nullptr) {
        const auto& presentation = operator_services_->presentation_control();
        snapshot.output_safety_locked = presentation.output_safety().state().locked;
    }
    const auto& program = presentation_.program();
    snapshot.program_mode = program_mode(program.mode);
    snapshot.show_background = program.show_background;
    snapshot.show_text = program.show_text;
    if (program.live_cue.has_value()) {
        const auto live_content_kind = content_kind(program.live_cue->content);
        const auto live_content_id = content_id(program.live_cue->content);
        const auto live_cue_id = program.live_cue->cue.value;
        std::string label;
        std::string summary;
        int number = 0;
        if (remote_live_cue_display_cache_.has_value() &&
            remote_live_cue_display_cache_->content_kind == live_content_kind &&
            remote_live_cue_display_cache_->content_id == live_content_id) {
            const auto cue = std::find_if(
                remote_live_cue_display_cache_->cues.begin(),
                remote_live_cue_display_cache_->cues.end(),
                [&](const auto& candidate) { return candidate.id == live_cue_id; });
            if (cue != remote_live_cue_display_cache_->cues.end()) {
                label = cue->label;
                summary = cue->summary;
                number = cue->number;
            }
        }
        snapshot.live_cue = remote::RemoteLiveCue{
            live_content_kind,
            live_content_id,
            live_cue_id,
            std::move(label),
            std::move(summary),
            number,
        };
    }
    return snapshot;
}

domain::Status ShekinahWindow::execute_remote_command(const remote::RemoteCommand& command) {
    if (!project_open()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "Open a project before using remote control"});
    }
    auto& controls = operator_services_->presentation_control();
    domain::Status result = domain::success();
    switch (command.kind) {
        case remote::RemoteCommandKind::select_service_item:
            result = controls.select_service_item(
                domain::ServiceOrderItemId{command.service_order_item_id});
            if (result) {
                refresh_cues();
                update_program_status();
            }
            break;
        case remote::RemoteCommandKind::take_live:
            result = controls.select_service_item(
                domain::ServiceOrderItemId{command.service_order_item_id});
            if (result) {
                refresh_cues();
                result = controls.take_live(domain::CueId{command.cue_id});
            }
            if (result) {
                update_program_status();
            }
            break;
        case remote::RemoteCommandKind::previous:
            result = controls.previous();
            if (result) {
                update_program_status();
            }
            break;
        case remote::RemoteCommandKind::next:
            result = controls.next();
            if (result) {
                update_program_status();
            }
            break;
        case remote::RemoteCommandKind::clear_screen:
            result = controls.clear_screen();
            if (result) {
                update_program_status();
            }
            break;
        case remote::RemoteCommandKind::clear_text_layer:
            result = controls.clear_text_layer();
            if (result) {
                update_program_status();
            }
            break;
        case remote::RemoteCommandKind::blackout:
            result = controls.black();
            if (result) {
                update_program_status();
            }
            break;
    }
    return result;
}

}  // namespace shekinah::ui
