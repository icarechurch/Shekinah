#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <QEventLoop>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QTcpSocket>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <functional>
#include <string>
#include <utility>

#include "shekinah/remote/remote_control_server.hpp"

namespace {

using Json = nlohmann::json;

QCoreApplication& ensure_qcore_application() {
    static int argc = 1;
    static char application_name[] = "shekinah_remote_control_tests";
    static char* argv[] = {application_name, nullptr};
    static QCoreApplication application{argc, argv};
    return application;
}

QByteArray request_response(shekinah::remote::RemoteControlServer& server,
                            QByteArray method,
                            QByteArray target,
                            QByteArray body = {},
                            QByteArray token = {},
                            QHostAddress address = QHostAddress::LocalHost) {
    QTcpSocket socket;
    socket.connectToHost(address, server.port());
    REQUIRE(socket.waitForConnected(1000));

    QByteArray message = method + " " + target + " HTTP/1.1\r\nHost: localhost\r\n";
    if (!token.isEmpty()) {
        message += "Authorization: Bearer " + token + "\r\n";
    }
    if (!body.isEmpty()) {
        message += "Content-Type: application/json\r\nContent-Length: " +
                   QByteArray::number(body.size()) + "\r\n";
    }
    message += "Connection: close\r\n\r\n" + body;
    REQUIRE(socket.write(message) == message.size());
    REQUIRE(socket.waitForBytesWritten(1000));

    QByteArray response;
    for (int attempt = 0; attempt < 50 && socket.state() != QAbstractSocket::UnconnectedState;
         ++attempt) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        response += socket.readAll();
        if (socket.bytesAvailable() == 0 && !socket.waitForReadyRead(50)) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        }
    }
    response += socket.readAll();
    const auto separator = response.indexOf("\r\n\r\n");
    INFO(response.toStdString());
    REQUIRE(separator >= 0);
    return response;
}

Json request(shekinah::remote::RemoteControlServer& server,
             QByteArray method,
             QByteArray target,
             QByteArray body = {},
             QByteArray token = {},
             QHostAddress address = QHostAddress::LocalHost) {
    const auto response = request_response(
        server, std::move(method), std::move(target), std::move(body), std::move(token), address);
    const auto separator = response.indexOf("\r\n\r\n");
    return Json::parse(response.mid(separator + 4).toStdString());
}

shekinah::remote::RemoteControlSnapshot snapshot_with_revision(std::uint64_t revision) {
    shekinah::remote::RemoteControlSnapshot snapshot;
    snapshot.revision = revision;
    snapshot.project_open = true;
    snapshot.project_title = "Sunday";
    snapshot.service_order.push_back({"item-1", "Welcome", "song", "song-1", 2, false});
    snapshot.selected_item_id = "item-1";
    snapshot.selected_item_cues.push_back({"cue-1", "Verse 1", "First line", 1});
    snapshot.program_mode = "clear";
    snapshot.live_cue = shekinah::remote::RemoteLiveCue{
        "song", "song-1", "cue-1", "Verse 1", "First line", 1};
    return snapshot;
}

}  // namespace

TEST_CASE("remote health is public while state requires the pairing token") {
    ensure_qcore_application();
    shekinah::remote::RemoteControlServer server;
    auto snapshot = snapshot_with_revision(7);
    REQUIRE(server.start(
        shekinah::remote::RemoteServerOptions{{QHostAddress::LocalHost}, 0, "test-token"},
        [&] { return snapshot; },
        [](const shekinah::remote::RemoteCommand&) { return shekinah::domain::success(); }));

    const auto health = request(server, "GET", "/api/v1/health");
    REQUIRE(health["ok"] == true);
    REQUIRE(health["api_version"] == shekinah::remote::kRemoteApiVersion);

    const auto unauthorized = request(server, "GET", "/api/v1/state");
    REQUIRE(unauthorized["ok"] == false);
    REQUIRE(unauthorized["error"]["code"] == "unauthorized");

    const auto state = request(server, "GET", "/api/v1/state", {}, "test-token");
    REQUIRE(state["ok"] == true);
    REQUIRE(state["state"]["revision"] == 7);
    REQUIRE(state["state"]["service_order"].size() == 1);
    REQUIRE(state["state"]["service_order"][0]["title"] == "Welcome");
    REQUIRE(state["state"].contains("selected_item_cues"));
    REQUIRE(state["state"]["selected_item_cues"].size() == 1);
    REQUIRE(state["state"]["selected_item_cues"][0]["id"] == "cue-1");
    REQUIRE(state["state"]["selected_item_cues"][0]["label"] == "Verse 1");
    REQUIRE(state["state"]["selected_item_cues"][0]["summary"] == "First line");
    REQUIRE(state["state"]["selected_item_cues"][0]["number"] == 1);
    REQUIRE(state["state"]["live_cue"]["content_kind"] == "song");
    REQUIRE(state["state"]["live_cue"]["content_id"] == "song-1");
    REQUIRE(state["state"]["live_cue"]["cue_id"] == "cue-1");
    REQUIRE(state["state"]["live_cue"]["label"] == "Verse 1");
    REQUIRE(state["state"]["live_cue"]["summary"] == "First line");
    REQUIRE(state["state"]["live_cue"]["number"] == 1);
    server.stop();
}

TEST_CASE("remote program preview returns an authenticated PNG and its content revision") {
    ensure_qcore_application();
    shekinah::remote::RemoteControlServer server;
    auto snapshot = snapshot_with_revision(5);
    snapshot.program_preview_revision = 12;
    const QByteArray preview_png = QByteArray::fromHex("89504e470d0a1a0a");
    REQUIRE(server.start(
        shekinah::remote::RemoteServerOptions{{QHostAddress::LocalHost}, 0, "preview-token"},
        [&] { return snapshot; },
        [](const shekinah::remote::RemoteCommand&) { return shekinah::domain::success(); },
        [&] { return preview_png; }));

    const auto unauthorized = request(server, "GET", "/api/v1/preview");
    REQUIRE(unauthorized["ok"] == false);
    REQUIRE(unauthorized["error"]["code"] == "unauthorized");

    const auto response = request_response(
        server, "GET", "/api/v1/preview", {}, "preview-token");
    const auto separator = response.indexOf("\r\n\r\n");
    const auto headers = response.left(separator).toLower();
    REQUIRE(headers.contains("content-type: image/png"));
    REQUIRE(headers.contains("x-program-preview-revision: 12"));
    REQUIRE(response.mid(separator + 4) == preview_png);
    server.stop();
}

TEST_CASE("remote commands enforce revisions and return the resulting state") {
    ensure_qcore_application();
    shekinah::remote::RemoteControlServer server;
    auto snapshot = snapshot_with_revision(3);
    int handled = 0;
    REQUIRE(server.start(
        shekinah::remote::RemoteServerOptions{{QHostAddress::LocalHost}, 0, "command-token"},
        [&] { return snapshot; },
        [&](const shekinah::remote::RemoteCommand& command) {
            REQUIRE(command.kind == shekinah::remote::RemoteCommandKind::select_service_item);
            REQUIRE(command.service_order_item_id == "item-1");
            ++handled;
            ++snapshot.revision;
            snapshot.selected_item_id = "item-1";
            return shekinah::domain::success();
        }));

    const auto stale = request(
        server, "POST", "/api/v1/commands",
        R"({"type":"select_service_item","service_order_item_id":"item-1","expected_revision":2})",
        "command-token");
    REQUIRE(stale["ok"] == false);
    REQUIRE(stale["error"]["code"] == "stale_revision");
    REQUIRE(handled == 0);

    const auto accepted = request(
        server, "POST", "/api/v1/commands",
        R"({"type":"select_service_item","service_order_item_id":"item-1","expected_revision":3})",
        "command-token");
    REQUIRE(accepted["ok"] == true);
    REQUIRE(accepted["state"]["revision"] == 4);
    REQUIRE(accepted["state"]["selected_item_id"] == "item-1");
    REQUIRE(handled == 1);
    server.stop();
}

TEST_CASE("remote snapshot changes advance revision even when provider revision is unchanged") {
    ensure_qcore_application();
    shekinah::remote::RemoteControlServer server;
    auto snapshot = snapshot_with_revision(7);
    int handled = 0;
    REQUIRE(server.start(
        shekinah::remote::RemoteServerOptions{{QHostAddress::LocalHost}, 0, "snapshot-token"},
        [&] { return snapshot; },
        [&](const shekinah::remote::RemoteCommand&) {
            ++handled;
            return shekinah::domain::success();
        }));

    const auto initial = request(server, "GET", "/api/v1/state", {}, "snapshot-token");
    REQUIRE(initial["state"]["revision"] == 7);

    snapshot.selected_item_cues.push_back({"cue-2", "Verse 2", "Second line", 2});
    const auto changed = request(server, "GET", "/api/v1/state", {}, "snapshot-token");
    REQUIRE(changed["state"]["revision"] == 8);
    REQUIRE(changed["state"]["selected_item_cues"].size() == 2);

    const auto stale = request(
        server, "POST", "/api/v1/commands",
        R"({"type":"select_service_item","service_order_item_id":"item-1","expected_revision":7})",
        "snapshot-token");
    REQUIRE(stale["error"]["code"] == "stale_revision");
    REQUIRE(handled == 0);
    server.stop();
}

TEST_CASE("remote state includes the program preview revision in change detection") {
    ensure_qcore_application();
    shekinah::remote::RemoteControlServer server;
    auto snapshot = snapshot_with_revision(4);
    snapshot.program_preview_revision = 1;
    REQUIRE(server.start(
        shekinah::remote::RemoteServerOptions{{QHostAddress::LocalHost}, 0, "revision-token"},
        [&] { return snapshot; },
        [](const shekinah::remote::RemoteCommand&) { return shekinah::domain::success(); }));

    const auto initial = request(server, "GET", "/api/v1/state", {}, "revision-token");
    REQUIRE(initial["state"]["program_preview_revision"] == 1);
    REQUIRE(initial["state"]["revision"] == 4);

    snapshot.program_preview_revision = 2;
    const auto changed = request(server, "GET", "/api/v1/state", {}, "revision-token");
    REQUIRE(changed["state"]["program_preview_revision"] == 2);
    REQUIRE(changed["state"]["revision"] == 5);
    server.stop();
}

TEST_CASE("remote command parser rejects malformed and unsupported requests") {
    ensure_qcore_application();
    shekinah::remote::RemoteControlServer server;
    REQUIRE(server.start(
        shekinah::remote::RemoteServerOptions{{QHostAddress::LocalHost}, 0, "parser-token"},
        [] { return shekinah::remote::RemoteControlSnapshot{}; },
        [](const shekinah::remote::RemoteCommand&) { return shekinah::domain::success(); }));

    const auto malformed = request(server, "POST", "/api/v1/commands", "not-json", "parser-token");
    REQUIRE(malformed["ok"] == false);
    REQUIRE(malformed["error"]["code"] == "invalid_json");

    const auto unsupported = request(
        server, "POST", "/api/v1/commands", R"({"type":"delete_project"})", "parser-token");
    REQUIRE(unsupported["ok"] == false);
    REQUIRE(unsupported["error"]["code"] == "invalid_command");
    server.stop();
}

TEST_CASE("remote server listens on every configured address on one port") {
    ensure_qcore_application();
    const auto recommended =
        shekinah::remote::RemoteControlServer::recommended_bind_addresses();
    REQUIRE(std::find(recommended.begin(), recommended.end(), QHostAddress::LocalHost) !=
            recommended.end());
    shekinah::remote::RemoteControlServer server;
    const std::vector<QHostAddress> addresses{QHostAddress::LocalHost,
                                               QHostAddress{QStringLiteral("127.0.0.2")}};
    REQUIRE(server.start(
        shekinah::remote::RemoteServerOptions{addresses, 0, "multi-listener-token"},
        [] { return shekinah::remote::RemoteControlSnapshot{}; },
        [](const shekinah::remote::RemoteCommand&) { return shekinah::domain::success(); }));

    REQUIRE(server.is_running());
    REQUIRE(server.listen_addresses().size() == addresses.size());
    REQUIRE(server.port() != 0);
    for (const auto& address : addresses) {
        const auto health = request(server, "GET", "/api/v1/health", {}, {}, address);
        REQUIRE(health["ok"] == true);
    }
    server.stop();
    REQUIRE_FALSE(server.is_running());
}

TEST_CASE("LAN listeners only use Wi-Fi and Ethernet network interfaces") {
    using InterfaceType = QNetworkInterface::InterfaceType;
    CHECK(shekinah::remote::RemoteControlServer::is_lan_eligible_interface_type(
        InterfaceType::Wifi));
    CHECK(shekinah::remote::RemoteControlServer::is_lan_eligible_interface_type(
        InterfaceType::Ethernet));
    CHECK_FALSE(shekinah::remote::RemoteControlServer::is_lan_eligible_interface_type(
        InterfaceType::Virtual));
    CHECK_FALSE(shekinah::remote::RemoteControlServer::is_lan_eligible_interface_type(
        InterfaceType::Loopback));
    CHECK_FALSE(shekinah::remote::RemoteControlServer::is_lan_eligible_interface_type(
        InterfaceType::Unknown));
}
