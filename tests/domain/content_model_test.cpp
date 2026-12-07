#include <catch2/catch_test_macros.hpp>

#include "shekinah/domain/model.hpp"

using namespace shekinah::domain;

TEST_CASE("a song stores ordered lyric slides and a default background") {
    Song song{SongId{"song-a"}, "Goodness of God", std::nullopt, {}};
    song.slides.push_back(Slide{CueId{"verse-1"}, "Verse 1", {"I've loved You"}, std::nullopt});
    song.default_background = BackgroundRef{AssetId{"video-a"}, FitMode::cover};

    REQUIRE(song.slides.front().section == "Verse 1");
    REQUIRE(song.default_background->asset.value == "video-a");
}

TEST_CASE("service order entries reference reusable content") {
    ServiceOrderItem item{ServiceOrderItemId{"item-a"}, ContentRef::song("song-a"), 7};
    REQUIRE(item.content.kind == ContentKind::song);
    REQUIRE(item.ordinal == 7);
}

TEST_CASE("media cues reference one reusable image or video asset") {
    const MediaCue cue{MediaId{"media-a"}, "Welcome", AssetId{"asset-a"}};
    const auto reference = ContentRef::media(cue.id.value);

    REQUIRE(cue.title == "Welcome");
    REQUIRE(cue.asset == AssetId{"asset-a"});
    REQUIRE(reference.kind == ContentKind::media);
    REQUIRE(std::get<MediaId>(reference.id) == cue.id);
}

TEST_CASE("slide transition overrides the song default and falls back when absent") {
    const LyricsTransition song_transition{LyricsTransitionType::fade, 400};
    const LyricsTransition slide_transition{LyricsTransitionType::slide_left, 250};
    const Song song{
        SongId{"song-a"},
        "Goodness of God",
        std::nullopt,
        {Slide{CueId{"verse-1"}, "Verse 1", {"I've loved You"}, std::nullopt},
         Slide{CueId{"chorus-1"},
               "Chorus",
               {"You never fail"},
               std::nullopt,
               slide_transition}},
        song_transition,
    };

    REQUIRE(resolve_lyrics_transition(song, song.slides[0]) == song_transition);
    REQUIRE(resolve_lyrics_transition(song, song.slides[1]) == slide_transition);
}

TEST_CASE("slide text style defaults preserve the existing lyric presentation") {
    const Slide slide{CueId{"verse-1"}, "Verse", {"I have loved You"}, std::nullopt};

    REQUIRE(slide.text_style.font_family.empty());
    REQUIRE(slide.text_style.font_size_px == 0);
    REQUIRE(slide.text_style.bold);
    REQUIRE_FALSE(slide.text_style.italic);
    REQUIRE(slide.text_style.alignment == SlideTextAlignment::center);
}
