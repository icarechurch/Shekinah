#pragma once

#include <QMainWindow>
#include <QString>

#include <cstddef>
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "shekinah/application/presentation_service.hpp"
#include "shekinah/domain/model.hpp"
#include "shekinah/domain/result.hpp"
#include "shekinah/media/performance_profile.hpp"
#include "shekinah/media/transition.hpp"
#include "shekinah/ui/support/theme.hpp"

namespace shekinah::media {
class AudienceOutput;
}

namespace shekinah::remote {
class RemoteControlServer;
struct RemoteControlSnapshot;
struct RemoteCommand;
}

class QActionGroup;
class QTimer;

namespace shekinah::ui {

class LibraryDockWidget;
class OperatorPage;
class ProjectFeatureServices;
class OperatorFeatureServices;
class AudienceOutputCoordinator;
class WindowResourceServices;
class StageOutputCoordinator;
enum class PlaylistRefreshMode;

class ShekinahWindow final : public QMainWindow {
public:
    explicit ShekinahWindow(QWidget* parent = nullptr);
    ~ShekinahWindow() override;
    domain::Status open_project(const std::filesystem::path& root);
    domain::Result<domain::AssetRecord> import_asset_file(const std::filesystem::path& source);
    domain::Result<domain::Song> import_song_file(const std::filesystem::path& source);
    domain::Result<domain::SermonDeck> import_sermon_files(
        std::vector<std::filesystem::path> sources, std::string title, bool preserve_order = false);
    domain::Status set_slide_background(const domain::CueId& cue, const domain::AssetId& asset);
    media::AudienceOutput* audience_output();
    void sample_memory_usage(std::size_t working_set_bytes);
    [[nodiscard]] std::size_t last_working_set_bytes() const noexcept;
    [[nodiscard]] bool live_media_admitted() const noexcept;
    [[nodiscard]] bool project_open() const noexcept;
    [[nodiscard]] const std::filesystem::path& project_root() const noexcept;
    void refresh_playlist(PlaylistRefreshMode mode);

    [[nodiscard]] OperatorPage* operator_page() const noexcept { return operator_page_; }
    [[nodiscard]] LibraryDockWidget* library_dock() const noexcept { return library_dock_; }
    void set_theme(ThemeId id);
    [[nodiscard]] ThemeId theme() const noexcept;

private:
    struct RemoteCueDisplay {
        std::string id;
        std::string label;
        std::string summary;
        int number{0};
    };
    struct RemoteLiveCueDisplayCache {
        std::string content_kind;
        std::string content_id;
        std::vector<RemoteCueDisplay> cues;
    };

    OperatorPage* operator_page_{nullptr};
    LibraryDockWidget* library_dock_{nullptr};
    application::PresentationService presentation_;
    std::unique_ptr<ProjectFeatureServices> project_services_;
    std::unique_ptr<OperatorFeatureServices> operator_services_;
    std::unique_ptr<AudienceOutputCoordinator> audience_output_services_;
    std::unique_ptr<StageOutputCoordinator> stage_output_services_;
    std::unique_ptr<WindowResourceServices> resource_services_;
    std::unique_ptr<remote::RemoteControlServer> remote_server_;
    QTimer* resource_timer_{nullptr};
    std::uint64_t remote_revision_{0};
    std::optional<RemoteLiveCueDisplayCache> remote_live_cue_display_cache_;
    bool remote_server_lan_enabled_{false};
    QActionGroup* theme_actions_{nullptr};
    media::TransitionSpec lyrics_transition_{};
    media::PerformanceProfile performance_profile_{};
    void apply_theme();
    void sync_theme_actions();
    void configure_window_actions();
    void configure_remote_control_menu();
    void configure_window_menu();
    void configure_file_menu();
    void configure_presentation_menu();
    void configure_view_menu();
    void set_lyrics_transition_type(media::TransitionType type);
    void set_lyrics_transition_duration(std::chrono::milliseconds duration);
    void set_performance_mode(media::PerformanceMode mode);
    void configure_feature_handlers();
    void configure_library_handlers();
    void configure_operator_feature_handlers();
    void configure_operator();
    void configure_operator_output_handlers();
    void refresh_library();
    void refresh_service_order();
    void close_project();
    void refresh_cues();
    void update_program_status();
    void present_live_media();
    QString asset_name_for_cue(const domain::CueId& cue) const;
    void remove_asset_from_song(const domain::CueId& cue);
    void apply_asset_to_song(domain::ContentRef content, domain::AssetId asset);
    void apply_asset_to_slide(domain::CueId cue, domain::AssetId asset);
    void insert_asset_at_slide_position(std::size_t index, domain::AssetId asset);
    void choose_background(const domain::CueId& cue);
    void import_asset();
    void export_project_backup();
    void restore_project_backup();
    void start_remote_control(bool lan_enabled = false);
    void stop_remote_control();
    void show_remote_pairing();
    [[nodiscard]] remote::RemoteControlSnapshot remote_snapshot() const;
    [[nodiscard]] domain::Status execute_remote_command(
        const remote::RemoteCommand& command);
    void create_media_cue(domain::AssetId asset);
    void edit_stage_notes();
    void import_song_text();
    void import_sermon_deck();
    void create_playlist();
    void select_playlist(domain::PlaylistId id);
    void rename_playlist(domain::PlaylistId id);
    void delete_playlist(domain::PlaylistId id);
    void create_sermon();
    void edit_sermon(const domain::SermonId& id);
    void create_song();
    void edit_song(const domain::SongId& id);
    void show_inspector(const domain::CueId& cue);
    void save_inspected_slide(domain::CueId cue,
                              std::string section,
                              std::vector<std::string> lines,
                              domain::FitMode fit,
                              std::optional<domain::LyricsTransition> transition,
                              domain::SlideTextStyle text_style);
    void duplicate_slide(const domain::CueId& cue);
    void delete_slide(const domain::CueId& cue);
};

}  // namespace shekinah::ui
