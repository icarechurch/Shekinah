#include "shekinah/remote/remote_control_server.hpp"

#include <QByteArrayList>
#include <QMetaObject>
#include <QNetworkInterface>
#include <QUuid>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <charconv>
#include <limits>
#include <string_view>
#include <utility>

namespace shekinah::remote {
namespace {

using Json = nlohmann::json;

constexpr qsizetype kMaxRequestBytes = 1024 * 1024;
constexpr qsizetype kMaxBodyBytes = 256 * 1024;

struct HttpRequest {
    QByteArray method;
    QByteArray target;
    QHash<QByteArray, QByteArray> headers;
    QByteArray body;
};

struct HttpResponse {
    int status{200};
    QByteArray reason{"OK"};
    QByteArray body;
    QByteArray content_type{"application/json; charset=utf-8"};
    QByteArray additional_headers;
};

QByteArray json_body(const Json& json) {
    return QByteArray::fromStdString(json.dump());
}

HttpResponse json_response(int status, QByteArray reason, Json body) {
    return HttpResponse{
        status, std::move(reason), json_body(body), "application/json; charset=utf-8", {}};
}

Json error_json(std::string code, std::string message) {
    return Json{{"ok", false},
                {"api_version", kRemoteApiVersion},
                {"error", {{"code", std::move(code)}, {"message", std::move(message)}}}};
}

Json snapshot_json(const RemoteControlSnapshot& snapshot) {
    Json service_order = Json::array();
    for (const auto& item : snapshot.service_order) {
        service_order.push_back({{"id", item.id},
                                 {"title", item.title},
                                 {"content_kind", item.content_kind},
                                 {"content_id", item.content_id},
                                 {"slide_count", item.slide_count},
                                 {"is_live", item.is_live}});
    }
    Json selected_item_cues = Json::array();
    for (const auto& cue : snapshot.selected_item_cues) {
        selected_item_cues.push_back({{"id", cue.id},
                                      {"label", cue.label},
                                      {"summary", cue.summary},
                                      {"number", cue.number}});
    }

    Json result{{"revision", snapshot.revision},
                {"program_preview_revision", snapshot.program_preview_revision},
                {"project_open", snapshot.project_open},
                {"project_title", snapshot.project_title},
                {"service_order", std::move(service_order)},
                {"selected_item_cues", std::move(selected_item_cues)},
                {"program_mode", snapshot.program_mode},
                {"show_background", snapshot.show_background},
                {"show_text", snapshot.show_text},
                {"output_safety_locked", snapshot.output_safety_locked}};
    if (snapshot.active_playlist_id.has_value()) {
        result["active_playlist_id"] = *snapshot.active_playlist_id;
    } else {
        result["active_playlist_id"] = nullptr;
    }
    if (snapshot.selected_item_id.has_value()) {
        result["selected_item_id"] = *snapshot.selected_item_id;
    } else {
        result["selected_item_id"] = nullptr;
    }
    if (snapshot.live_cue.has_value()) {
        result["live_cue"] = {{"content_kind", snapshot.live_cue->content_kind},
                               {"content_id", snapshot.live_cue->content_id},
                               {"cue_id", snapshot.live_cue->cue_id},
                               {"label", snapshot.live_cue->label},
                               {"summary", snapshot.live_cue->summary},
                               {"number", snapshot.live_cue->number}};
    } else {
        result["live_cue"] = nullptr;
    }
    return result;
}

std::optional<std::uint64_t> unsigned_number(const Json& value) {
    if (!value.is_number_unsigned()) {
        return std::nullopt;
    }
    return value.get<std::uint64_t>();
}

domain::Result<RemoteCommand> parse_command(const Json& json) {
    if (!json.is_object() || !json.contains("type") || !json["type"].is_string()) {
        return domain::Result<RemoteCommand>::fail(
            {domain::ErrorCode::invalid_input, "Command type is required"});
    }

    RemoteCommand command;
    const auto type = json["type"].get<std::string>();
    if (type == "select_service_item") {
        command.kind = RemoteCommandKind::select_service_item;
    } else if (type == "take_live") {
        command.kind = RemoteCommandKind::take_live;
    } else if (type == "previous") {
        command.kind = RemoteCommandKind::previous;
    } else if (type == "next") {
        command.kind = RemoteCommandKind::next;
    } else if (type == "clear_screen") {
        command.kind = RemoteCommandKind::clear_screen;
    } else if (type == "clear_text_layer") {
        command.kind = RemoteCommandKind::clear_text_layer;
    } else if (type == "blackout") {
        command.kind = RemoteCommandKind::blackout;
    } else {
        return domain::Result<RemoteCommand>::fail(
            {domain::ErrorCode::invalid_input, "Command type is not supported"});
    }

    if (json.contains("expected_revision")) {
        const auto revision = unsigned_number(json["expected_revision"]);
        if (!revision.has_value()) {
            return domain::Result<RemoteCommand>::fail(
                {domain::ErrorCode::invalid_input, "Expected revision must be an unsigned integer"});
        }
        command.expected_revision = *revision;
    }

    const auto read_string = [&](const char* key, std::string& target) -> domain::Status {
        if (!json.contains(key) || !json[key].is_string() || json[key].get<std::string>().empty()) {
            return domain::Status::fail(
                {domain::ErrorCode::invalid_input, std::string(key) + " is required"});
        }
        target = json[key].get<std::string>();
        return domain::success();
    };
    if (command.kind == RemoteCommandKind::select_service_item ||
        command.kind == RemoteCommandKind::take_live) {
        if (const auto valid = read_string("service_order_item_id", command.service_order_item_id);
            !valid) {
            return domain::Result<RemoteCommand>::fail(valid.error());
        }
    }
    if (command.kind == RemoteCommandKind::take_live) {
        if (const auto valid = read_string("cue_id", command.cue_id); !valid) {
            return domain::Result<RemoteCommand>::fail(valid.error());
        }
    }
    return domain::Result<RemoteCommand>::ok(std::move(command));
}

QByteArray header_value(const QHash<QByteArray, QByteArray>& headers, QByteArray name) {
    return headers.value(name.toLower());
}

bool parse_content_length(const QByteArray& value, qsizetype& length) {
    if (value.isEmpty()) {
        length = 0;
        return true;
    }
    bool ok = false;
    const auto parsed = value.toLongLong(&ok);
    if (!ok || parsed < 0 || parsed > kMaxBodyBytes) {
        return false;
    }
    length = static_cast<qsizetype>(parsed);
    return true;
}

bool is_private_ipv4(const QHostAddress& address) {
    if (address.protocol() != QAbstractSocket::IPv4Protocol) {
        return false;
    }
    bool valid = false;
    const auto value = address.toIPv4Address(&valid);
    if (!valid) {
        return false;
    }
    return (value & 0xFF000000U) == 0x0A000000U ||
           (value & 0xFFF00000U) == 0xAC100000U ||
           (value & 0xFFFF0000U) == 0xC0A80000U;
}

std::optional<HttpRequest> parse_request(const QByteArray& raw, qsizetype& consumed, int& error_status,
                                         QByteArray& error_reason) {
    const auto header_end = raw.indexOf("\r\n\r\n");
    if (header_end < 0) {
        return std::nullopt;
    }
    const auto header_block = raw.left(header_end);
    const auto lines = header_block.split('\n');
    if (lines.isEmpty()) {
        error_status = 400;
        error_reason = "Bad Request";
        return std::nullopt;
    }
    const auto request_line = lines.front().trimmed().split(' ');
    if (request_line.size() != 3 || request_line.at(2) != "HTTP/1.1") {
        error_status = 400;
        error_reason = "Bad Request";
        return std::nullopt;
    }

    HttpRequest request{request_line.at(0), request_line.at(1), {}, {}};
    for (qsizetype index = 1; index < lines.size(); ++index) {
        const auto separator = lines.at(index).indexOf(':');
        if (separator <= 0) {
            error_status = 400;
            error_reason = "Bad Request";
            return std::nullopt;
        }
        const auto name = lines.at(index).left(separator).trimmed().toLower();
        const auto value = lines.at(index).mid(separator + 1).trimmed();
        request.headers.insert(name, value);
    }

    qsizetype body_length = 0;
    if (!parse_content_length(header_value(request.headers, "content-length"), body_length)) {
        error_status = 413;
        error_reason = "Payload Too Large";
        return std::nullopt;
    }
    const qsizetype total_length = header_end + 4 + body_length;
    if (raw.size() < total_length) {
        return std::nullopt;
    }
    request.body = raw.mid(header_end + 4, body_length);
    consumed = total_length;
    return request;
}

QByteArray response_bytes(const HttpResponse& response) {
    QByteArray bytes;
    bytes += "HTTP/1.1 " + QByteArray::number(response.status) + " " + response.reason + "\r\n";
    if (!response.content_type.isEmpty()) {
        bytes += "Content-Type: " + response.content_type + "\r\n";
    }
    bytes += "Access-Control-Allow-Origin: *\r\n";
    bytes += "Access-Control-Allow-Headers: Authorization, Content-Type\r\n";
    bytes += "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    bytes += "Access-Control-Expose-Headers: X-Program-Preview-Revision\r\n";
    bytes += response.additional_headers;
    bytes += "Connection: close\r\n";
    bytes += "Content-Length: " + QByteArray::number(response.body.size()) + "\r\n\r\n";
    bytes += response.body;
    return bytes;
}

}  // namespace

RemoteControlServer::RemoteControlServer(QObject* parent) : QObject(parent) {
}

RemoteControlServer::~RemoteControlServer() { stop(); }

domain::Status RemoteControlServer::start(RemoteServerOptions options,
                                           SnapshotProvider snapshot_provider,
                                           CommandHandler command_handler,
                                           PreviewProvider preview_provider) {
    if (is_running()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "Remote control server is already running"});
    }
    if (!snapshot_provider || !command_handler) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "Remote control callbacks are required"});
    }
    if (options.token.isEmpty()) {
        options.token = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
    std::vector<QHostAddress> addresses;
    for (const auto& address : options.bind_addresses) {
        if (std::find(addresses.begin(), addresses.end(), address) == addresses.end()) {
            addresses.push_back(address);
        }
    }
    if (addresses.empty()) {
        return domain::Status::fail(
            {domain::ErrorCode::invalid_input, "At least one remote bind address is required"});
    }

    std::vector<std::unique_ptr<QTcpServer>> listeners;
    quint16 listen_port = options.port;
    for (const auto& address : addresses) {
        auto listener = std::make_unique<QTcpServer>();
        if (!listener->listen(address, listen_port)) {
            const auto error = listener->errorString().toStdString();
            return domain::Status::fail(
                {domain::ErrorCode::io_failure,
                 "Could not start remote control server: " + error});
        }
        if (listen_port == 0) {
            listen_port = listener->serverPort();
        }
        auto* listener_ptr = listener.get();
        QObject::connect(listener_ptr, &QTcpServer::newConnection, this, [this, listener_ptr] {
            accept_connections(listener_ptr);
        });
        listeners.push_back(std::move(listener));
    }

    servers_ = std::move(listeners);
    listen_addresses_ = std::move(addresses);
    port_ = listen_port;
    token_ = std::move(options.token);
    snapshot_provider_ = std::move(snapshot_provider);
    command_handler_ = std::move(command_handler);
    preview_provider_ = std::move(preview_provider);
    last_snapshot_.reset();
    revision_ = 0;
    return domain::success();
}

void RemoteControlServer::stop() noexcept {
    for (const auto& server : servers_) {
        server->close();
    }
    const auto sockets = request_buffers_.keys();
    for (auto* socket : sockets) {
        if (socket != nullptr) {
            socket->disconnect(this);
            socket->disconnectFromHost();
            socket->deleteLater();
        }
    }
    request_buffers_.clear();
    servers_.clear();
    listen_addresses_.clear();
    port_ = 0;
    snapshot_provider_ = {};
    command_handler_ = {};
    preview_provider_ = {};
    last_snapshot_.reset();
    revision_ = 0;
    token_.clear();
}

RemoteControlSnapshot RemoteControlServer::current_snapshot() {
    auto snapshot = snapshot_provider_();
    const auto provider_revision = snapshot.revision;
    snapshot.revision = 0;

    if (!last_snapshot_.has_value()) {
        revision_ = provider_revision;
    } else if (*last_snapshot_ != snapshot && revision_ < std::numeric_limits<std::uint64_t>::max()) {
        ++revision_;
    }
    revision_ = std::max(revision_, provider_revision);
    last_snapshot_ = snapshot;
    snapshot.revision = revision_;
    return snapshot;
}

void RemoteControlServer::accept_connections(QTcpServer* server) {
    while (server != nullptr && server->hasPendingConnections()) {
        auto* socket = server->nextPendingConnection();
        if (socket == nullptr) {
            continue;
        }
        request_buffers_.insert(socket, {});
        QObject::connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
            read_socket(socket);
        });
        QObject::connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            disconnect_socket(socket);
        });
    }
}

bool RemoteControlServer::is_lan_eligible_interface_type(
    QNetworkInterface::InterfaceType type) noexcept {
    return type == QNetworkInterface::Wifi || type == QNetworkInterface::Ethernet;
}

std::vector<QHostAddress> RemoteControlServer::recommended_bind_addresses() {
    std::vector<QHostAddress> addresses{QHostAddress::LocalHost};
    for (const auto& interface : QNetworkInterface::allInterfaces()) {
        const auto flags = interface.flags();
        if (!is_lan_eligible_interface_type(interface.type()) ||
            !flags.testFlag(QNetworkInterface::IsUp) ||
            !flags.testFlag(QNetworkInterface::IsRunning) ||
            flags.testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }
        for (const auto& entry : interface.addressEntries()) {
            const auto& address = entry.ip();
            if (!is_private_ipv4(address) ||
                std::find(addresses.begin(), addresses.end(), address) != addresses.end()) {
                continue;
            }
            addresses.push_back(address);
        }
    }
    return addresses;
}

void RemoteControlServer::disconnect_socket(QTcpSocket* socket) {
    request_buffers_.remove(socket);
    socket->deleteLater();
}

void RemoteControlServer::read_socket(QTcpSocket* socket) {
    if (socket == nullptr || !request_buffers_.contains(socket)) {
        return;
    }
    auto& buffer = request_buffers_[socket];
    buffer += socket->readAll();
    if (buffer.size() > kMaxRequestBytes) {
        socket->write(response_bytes(json_response(
            413, "Payload Too Large", error_json("request_too_large", "Request exceeds the size limit"))));
        socket->disconnectFromHost();
        return;
    }

    qsizetype consumed = 0;
    int parse_error = 0;
    QByteArray parse_reason = "Bad Request";
    const auto request = parse_request(buffer, consumed, parse_error, parse_reason);
    if (!request.has_value()) {
        if (buffer.contains("\r\n\r\n") && parse_error != 0) {
            socket->write(response_bytes(json_response(
                parse_error, parse_reason, error_json("request_invalid", "Request body is invalid"))));
            socket->disconnectFromHost();
        }
        return;
    }
    buffer.remove(0, consumed);

    auto response = json_response(404, "Not Found", error_json("not_found", "Remote route was not found"));
    const auto method = request->method.toUpper();
    if (method == "OPTIONS") {
        response = HttpResponse{204, "No Content", {}, {}, {}};
    } else if (request->target == "/api/v1/health" && method == "GET") {
        response = json_response(200, "OK", Json{{"ok", true},
                                                  {"api_version", kRemoteApiVersion},
                                                  {"service", "shekinah"},
                                                  {"authenticated", false}});
    } else if (request->target == "/api/v1/state" && method == "GET") {
        if (header_value(request->headers, "authorization") != "Bearer " + token_) {
            response = json_response(401, "Unauthorized",
                                      error_json("unauthorized", "A valid remote access token is required"));
        } else {
            response = json_response(200, "OK", Json{{"ok", true},
                                                      {"api_version", kRemoteApiVersion},
                                                      {"state", snapshot_json(current_snapshot())}});
        }
    } else if (request->target == "/api/v1/preview" && method == "GET") {
        if (header_value(request->headers, "authorization") != "Bearer " + token_) {
            response = json_response(401, "Unauthorized",
                                      error_json("unauthorized", "A valid remote access token is required"));
        } else if (!preview_provider_) {
            response = json_response(503, "Service Unavailable",
                                     error_json("preview_unavailable", "The program preview is unavailable"));
        } else {
            const auto snapshot = current_snapshot();
            const auto image = preview_provider_();
            if (image.isEmpty()) {
                response = json_response(
                    503, "Service Unavailable",
                    error_json("preview_unavailable", "The program preview is unavailable"));
            } else {
                response = HttpResponse{
                    200,
                    "OK",
                    image,
                    "image/png",
                    "Cache-Control: no-store\r\nX-Program-Preview-Revision: " +
                        QByteArray::number(snapshot.program_preview_revision) + "\r\n"};
            }
        }
    } else if (request->target == "/api/v1/commands" && method == "POST") {
        if (header_value(request->headers, "authorization") != "Bearer " + token_) {
            response = json_response(401, "Unauthorized",
                                      error_json("unauthorized", "A valid remote access token is required"));
        } else {
            try {
                const auto parsed = Json::parse(request->body);
                const auto command = parse_command(parsed);
                if (!command) {
                    response = json_response(400, "Bad Request",
                                             error_json("invalid_command", command.error().message));
                } else {
                    const auto before = current_snapshot();
                    if (command->expected_revision.has_value() &&
                        command->expected_revision != before.revision) {
                        response = json_response(409, "Conflict",
                                                 error_json("stale_revision", "Remote state is stale"));
                    } else {
                        const auto accepted = command_handler_(*command);
                        if (!accepted) {
                            response = json_response(422, "Unprocessable Entity",
                                                     error_json("command_rejected", accepted.error().message));
                        } else {
                            response = json_response(200, "OK", Json{{"ok", true},
                                                                      {"api_version", kRemoteApiVersion},
                                                                      {"state", snapshot_json(current_snapshot())}});
                        }
                    }
                }
            } catch (const Json::exception&) {
                response = json_response(400, "Bad Request",
                                         error_json("invalid_json", "Command body must be valid JSON"));
            }
        }
    } else if (method != "GET" && method != "POST") {
        response = json_response(405, "Method Not Allowed",
                                 error_json("method_not_allowed", "HTTP method is not supported"));
    }

    socket->write(response_bytes(response));
    socket->disconnectFromHost();
}

}  // namespace shekinah::remote
