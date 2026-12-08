#pragma once

#include <optional>
#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace shekinah::domain {

template <typename Tag>
struct StrongId {
    std::string value;

    StrongId() = default;
    explicit StrongId(std::string text) : value(std::move(text)) {}
    explicit StrongId(const char* text) : value(text) {}

    [[nodiscard]] bool empty() const noexcept { return value.empty(); }
    friend bool operator==(const StrongId&, const StrongId&) = default;
};

struct SongTag;
struct SermonTag;
struct AssetTag;
struct PlaylistTag;
struct PlaylistItemTag;
struct CueTag;
struct MediaTag;

using SongId = StrongId<SongTag>;
using SermonId = StrongId<SermonTag>;
using AssetId = StrongId<AssetTag>;
using PlaylistId = StrongId<PlaylistTag>;
using PlaylistItemId = StrongId<PlaylistItemTag>;
using ServiceOrderId = PlaylistId;
using ServiceOrderItemId = PlaylistItemId;
using CueId = StrongId<CueTag>;
using MediaId = StrongId<MediaTag>;

enum class AssetKind { image, video };

struct AssetRecord {
    AssetId id;
    AssetKind kind;
    std::string sha256;
    std::string relative_path;
    std::uint64_t size_bytes{0};
};

enum class ContentKind { song, sermon, media };

struct ContentRef {
    ContentKind kind;
    std::variant<SongId, SermonId, MediaId> id;

    static ContentRef song(std::string value) {
        return {ContentKind::song, SongId{std::move(value)}};
    }

    static ContentRef sermon(std::string value) {
        return {ContentKind::sermon, SermonId{std::move(value)}};
    }

    static ContentRef media(std::string value) {
        return {ContentKind::media, MediaId{std::move(value)}};
    }

    friend bool operator==(const ContentRef&, const ContentRef&) = default;
};

struct Playlist {
    PlaylistId id;
    std::string title;

    friend bool operator==(const Playlist&, const Playlist&) = default;
};

struct PlaylistItem {
    PlaylistItemId id;
    ContentRef content;
    std::int64_t ordinal{0};

    friend bool operator==(const PlaylistItem&, const PlaylistItem&) = default;
};

enum class FitMode { contain, cover, stretch };

enum class SlideTextAlignment { left, center, right };

struct SlideTextStyle {
    std::string font_family;
    int font_size_px{0};
    bool bold{true};
    bool italic{false};
    SlideTextAlignment alignment{SlideTextAlignment::center};

    friend bool operator==(const SlideTextStyle&, const SlideTextStyle&) = default;
};

enum class LyricsTransitionType {
    instant_cut,
    fade,
    crossfade,
    slide_left,
    slide_right,
    slide_up,
    slide_down,
    scale_in,
    scale_out,
};

struct LyricsTransition {
    LyricsTransitionType type{LyricsTransitionType::instant_cut};
    int duration_ms{0};

    friend bool operator==(const LyricsTransition&, const LyricsTransition&) = default;
};

struct BackgroundRef {
    AssetId asset;
    FitMode fit{FitMode::cover};
    friend bool operator==(const BackgroundRef&, const BackgroundRef&) = default;
};

struct Slide {
    CueId id;
    std::string section;
    std::vector<std::string> lines;
    std::optional<BackgroundRef> background;
    std::optional<LyricsTransition> lyrics_transition;
    SlideTextStyle text_style;

    Slide() = default;
    Slide(CueId cue_id,
          std::string section_label,
          std::vector<std::string> lyric_lines,
          std::optional<BackgroundRef> slide_background,
          std::optional<LyricsTransition> transition = {},
          SlideTextStyle slide_text_style = {})
        : id(std::move(cue_id)),
          section(std::move(section_label)),
          lines(std::move(lyric_lines)),
          background(std::move(slide_background)),
          lyrics_transition(std::move(transition)),
          text_style(std::move(slide_text_style)) {}

    friend bool operator==(const Slide&, const Slide&) = default;
};

struct Song {
    SongId id;
    std::string title;
    std::optional<BackgroundRef> default_background;
    std::vector<Slide> slides;
    std::optional<LyricsTransition> default_lyrics_transition;

    Song() = default;
    Song(SongId song_id,
         std::string song_title,
         std::optional<BackgroundRef> song_background,
         std::vector<Slide> song_slides,
         std::optional<LyricsTransition> transition = {})
        : id(std::move(song_id)),
          title(std::move(song_title)),
          default_background(std::move(song_background)),
          slides(std::move(song_slides)),
          default_lyrics_transition(std::move(transition)) {}
};

[[nodiscard]] inline std::optional<LyricsTransition> resolve_lyrics_transition(
    const Song& song, const Slide& slide) {
    return slide.lyrics_transition.has_value() ? slide.lyrics_transition
                                               : song.default_lyrics_transition;
}

struct SermonSlide {
    CueId id;
    AssetId image;
    friend bool operator==(const SermonSlide&, const SermonSlide&) = default;
};

struct SermonDeck {
    SermonId id;
    std::string title;
    std::vector<SermonSlide> slides;
};

struct MediaCue {
    MediaId id;
    std::string title;
    AssetId asset;

    [[nodiscard]] static CueId cue_id() { return CueId{"media"}; }

    friend bool operator==(const MediaCue&, const MediaCue&) = default;
};

struct StageNotes {
    std::string text;

    friend bool operator==(const StageNotes&, const StageNotes&) = default;
};

struct StageTimer {
    std::int64_t total_seconds{0};
    std::int64_t elapsed_seconds{0};
    bool running{false};

    [[nodiscard]] std::int64_t remaining_seconds() const noexcept {
        return total_seconds > elapsed_seconds ? total_seconds - elapsed_seconds : 0;
    }

    friend bool operator==(const StageTimer&, const StageTimer&) = default;
};

inline constexpr int kProjectBackupFormatVersion = 1;

struct ProjectBackupFile {
    std::string relative_path;
    std::uint64_t size_bytes{0};

    friend bool operator==(const ProjectBackupFile&, const ProjectBackupFile&) = default;
};

struct ProjectBackupManifest {
    int format_version{kProjectBackupFormatVersion};
    std::string project_title;
    std::vector<ProjectBackupFile> files;

    friend bool operator==(const ProjectBackupManifest&, const ProjectBackupManifest&) = default;
};

using ServiceOrderItem = PlaylistItem;

struct CueRef {
    ContentRef content;
    CueId cue;
    friend bool operator==(const CueRef&, const CueRef&) = default;
};

enum class ProgramMode { cue, clear, black };

enum class OutputSafetyOperation { clear_screen, clear_text_layer, blackout };

struct OutputSafetyState {
    bool locked{false};

    friend bool operator==(const OutputSafetyState&, const OutputSafetyState&) = default;
};

struct ProgramState {
    ProgramMode mode{ProgramMode::clear};
    std::optional<CueRef> live_cue;
    bool show_background{true};
    bool show_text{true};
    friend bool operator==(const ProgramState&, const ProgramState&) = default;
};

}  // namespace shekinah::domain
