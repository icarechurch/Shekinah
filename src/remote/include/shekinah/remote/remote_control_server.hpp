#pragma once

#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"

#include <QByteArray>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace shekinah::remote {

inline constexpr int kRemoteApiVersion = 1;

struct RemoteServiceOrderItem {
    std::string id;
    std::string title;
    std::string content_kind;
    std::string content_id;
    int slide_count{0};
    bool is_live{false};

    friend bool operator==(const RemoteServiceOrderItem&, const RemoteServiceOrderItem&) = default;
};

struct RemoteCue {
    std::string id;
    std::string label;
    std::string summary;
    int number{0};

    friend bool operator==(const RemoteCue&, const RemoteCue&) = default;
};

struct RemoteLiveCue {
    std::string content_kind;
    std::string content_id;
    std::string cue_id;
    std::string label;
    std::string summary;
    int number{0};

    friend bool operator==(const RemoteLiveCue&, const RemoteLiveCue&) = default;
};

struct RemoteControlSnapshot {
    std::uint64_t revision{0};
    bool project_open{false};
    std::string project_title;
    std::optional<std::string> active_playlist_id;
    std::vector<RemoteServiceOrderItem> service_order;
    std::optional<std::string> selected_item_id;
    std::vector<RemoteCue> selected_item_cues;
    std::string program_mode{"clear"};
    std::uint64_t program_preview_revision{0};
    std::optional<RemoteLiveCue> live_cue;
    bool show_background{true};
    bool show_text{true};
    bool output_safety_locked{false};

    friend bool operator==(const RemoteControlSnapshot&, const RemoteControlSnapshot&) = default;
};

enum class RemoteCommandKind {
    select_service_item,
    take_live,
    previous,
    next,
    clear_screen,
    clear_text_layer,
    blackout,
};

struct RemoteCommand {
    RemoteCommandKind kind{RemoteCommandKind::next};
    std::string service_order_item_id;
    std::string cue_id;
    std::optional<std::uint64_t> expected_revision;
};

struct RemoteServerOptions {
    std::vector<QHostAddress> bind_addresses{QHostAddress::LocalHost};
    quint16 port{47922};
    QString token;
};

class RemoteControlServer final : public QObject {
    Q_OBJECT

public:
    using SnapshotProvider = std::function<RemoteControlSnapshot()>;
    using CommandHandler = std::function<domain::Status(const RemoteCommand&)>;
    using PreviewProvider = std::function<QByteArray()>;

    explicit RemoteControlServer(QObject* parent = nullptr);
    ~RemoteControlServer() override;

    [[nodiscard]] domain::Status start(RemoteServerOptions options,
                                       SnapshotProvider snapshot_provider,
                                       CommandHandler command_handler,
                                       PreviewProvider preview_provider = {});
    void stop() noexcept;

    [[nodiscard]] bool is_running() const noexcept { return !servers_.empty(); }
    [[nodiscard]] quint16 port() const noexcept { return port_; }
    [[nodiscard]] const QString& token() const noexcept { return token_; }
    [[nodiscard]] const std::vector<QHostAddress>& listen_addresses() const noexcept {
        return listen_addresses_;
    }
    [[nodiscard]] static bool is_lan_eligible_interface_type(
        QNetworkInterface::InterfaceType type) noexcept;
    [[nodiscard]] static std::vector<QHostAddress> recommended_bind_addresses();

private:
    void accept_connections(QTcpServer* server);
    void read_socket(QTcpSocket* socket);
    void disconnect_socket(QTcpSocket* socket);
    [[nodiscard]] RemoteControlSnapshot current_snapshot();

    std::vector<std::unique_ptr<QTcpServer>> servers_;
    std::vector<QHostAddress> listen_addresses_;
    QHash<QTcpSocket*, QByteArray> request_buffers_;
    quint16 port_{0};
    QString token_;
    SnapshotProvider snapshot_provider_;
    CommandHandler command_handler_;
    PreviewProvider preview_provider_;
    std::optional<RemoteControlSnapshot> last_snapshot_;
    std::uint64_t revision_{0};
};

}  // namespace shekinah::remote
