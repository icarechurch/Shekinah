#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QImage>
#include <QMediaPlayer>
#include <QPainter>
#include <QScreen>
#include <QTemporaryFile>
#include <QVideoFrame>
#include <QVideoSink>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>

#include "shekinah/media/audience_output.hpp"
#include "shekinah/media/slide_renderer.hpp"

using namespace shekinah::domain;
using namespace shekinah::media;

namespace {

QApplication& ensure_qapplication() {
    static int argc = 1;
    static char application_name[] = "shekinah_media_tests";
    static char* argv[] = {application_name, nullptr};
    static QApplication application{argc, argv};
    return application;
}

}  // namespace

TEST_CASE("audience output supports movable and selected-screen fullscreen modes") {
    auto& application = ensure_qapplication();
    AudienceOutput output;
    output.show_movable();
    REQUIRE(output.mode() == OutputMode::movable);
    REQUIRE_FALSE(output.isFullScreen());

    REQUIRE(application.primaryScreen() != nullptr);
    output.show_fullscreen(application.primaryScreen());
    REQUIRE(output.mode() == OutputMode::fullscreen);
    REQUIRE(output.isFullScreen());

    output.show_movable();
    REQUIRE(output.mode() == OutputMode::movable);
}

TEST_CASE("audience output distinguishes clear, black, and live cue states") {
    ensure_qapplication();
    AudienceOutput output;
    output.present(ProgramState{ProgramMode::clear, std::nullopt});
    REQUIRE(output.program().mode == ProgramMode::clear);
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"chorus-1"}},
    });
    REQUIRE(output.program().live_cue->cue.value == "chorus-1");
    output.present(ProgramState{ProgramMode::black, std::nullopt});
    REQUIRE(output.program().mode == ProgramMode::black);
}

TEST_CASE("audience output renders clear mode without any text") {
    ensure_qapplication();
    AudienceOutput output;
    output.resize(320, 180);
    output.present(ProgramState{ProgramMode::clear, std::nullopt});

    QImage rendered{output.size(), QImage::Format_ARGB32_Premultiplied};
    rendered.fill(Qt::transparent);
    output.render(&rendered);

    const QColor clear_background{QStringLiteral("#101318")};
    bool all_background = true;
    for (int y = 0; y < rendered.height() && all_background; ++y) {
        for (int x = 0; x < rendered.width(); ++x) {
            if (rendered.pixelColor(x, y) != clear_background) {
                all_background = false;
                break;
            }
        }
    }
    REQUIRE(all_background);
}

TEST_CASE("audience output stores and clears live lyric text") {
    ensure_qapplication();
    AudienceOutput output;
    output.set_live_text(QStringLiteral("You are good\nAll the time"));

    REQUIRE(output.live_text() == QStringLiteral("You are good\nAll the time"));

    output.present(ProgramState{ProgramMode::clear, std::nullopt});

    REQUIRE(output.live_text().isEmpty());
}

TEST_CASE("audience output clears each presentation layer independently") {
    ensure_qapplication();
    AudienceOutput output;
    const ProgramState cue{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    };
    output.present(cue);
    output.set_live_text(QStringLiteral("Live lyrics"));

    output.present(ProgramState{
        ProgramMode::clear,
        cue.live_cue,
        false,
        true,
    });
    REQUIRE(output.program().live_cue == cue.live_cue);
    REQUIRE_FALSE(output.program().show_background);
    REQUIRE(output.live_text() == QStringLiteral("Live lyrics"));

    output.present(ProgramState{
        ProgramMode::cue,
        cue.live_cue,
        true,
        false,
    });
    REQUIRE(output.program().show_background);
    REQUIRE_FALSE(output.program().show_text);
    REQUIRE(output.live_text().isEmpty());
}

TEST_CASE("audience output paints centered slide content without the grid checkerboard") {
    ensure_qapplication();
    AudienceOutput output;
    output.resize(320, 180);
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });
    output.set_live_text(QStringLiteral("Aming Ama"));

    QImage rendered{output.size(), QImage::Format_ARGB32_Premultiplied};
    rendered.fill(Qt::transparent);
    output.render(&rendered);

    REQUIRE(rendered.pixelColor(4, 4) == QColor(QStringLiteral("#182337")));
    REQUIRE(rendered.pixelColor(20, 4) == QColor(QStringLiteral("#182337")));
    REQUIRE(rendered.pixelColor(5, 80) == QColor(QStringLiteral("#182337")));

    bool has_center_content = false;
    for (int y = 30; y < 150 && !has_center_content; ++y) {
        for (int x = 20; x < 300; ++x) {
            if (rendered.pixelColor(x, y) != QColor(QStringLiteral("#182337"))) {
                has_center_content = true;
                break;
            }
        }
    }
    REQUIRE(has_center_content);
}

TEST_CASE("audience output scales slide text for a church-sized screen") {
    ensure_qapplication();
    AudienceOutput output;
    output.resize(1920, 1080);
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });
    output.set_live_text(QStringLiteral("GINAWA MO’NG LAHAT\nPAG-IBIG MO AY TAPAT AT WAGAS"));

    QImage rendered{output.size(), QImage::Format_ARGB32_Premultiplied};
    rendered.fill(Qt::transparent);
    output.render(&rendered);

    const QColor background{QStringLiteral("#182337")};
    int min_x = rendered.width();
    int max_x = -1;
    int min_y = rendered.height();
    int max_y = -1;
    for (int y = 0; y < rendered.height(); ++y) {
        for (int x = 0; x < rendered.width(); ++x) {
            if (rendered.pixelColor(x, y) == background) {
                continue;
            }
            min_x = std::min(min_x, x);
            max_x = std::max(max_x, x);
            min_y = std::min(min_y, y);
            max_y = std::max(max_y, y);
        }
    }

    REQUIRE(max_x - min_x + 1 > 1200);
    REQUIRE(max_y - min_y + 1 > 140);
}

TEST_CASE("cue preview, program preview, and audience output match proportionally across sizes") {
    ensure_qapplication();
    const QString lyrics = QStringLiteral(
        "O DIYOS IKAW ANG TUNAY NA DAKILA SA MUNDO\nIKAW ANG HARING NAGMAHAL NG TULAD KO");
    const QColor background{QStringLiteral("#182337")};

    auto normalized_bounds = [&](SlideTextMode mode, QSize size) {
        SlideRenderer renderer;
        renderer.set_content(SlideRenderData{
            lyrics,
            {},
            FitMode::cover,
            true,
            false,
            mode,
            {},
            {},
        });
        QImage rendered{size, QImage::Format_ARGB32_Premultiplied};
        rendered.fill(background);
        QPainter painter{&rendered};
        renderer.paint(painter, rendered.rect());

        int min_x = rendered.width();
        int max_x = -1;
        int min_y = rendered.height();
        int max_y = -1;
        for (int y = 0; y < rendered.height(); ++y) {
            for (int x = 0; x < rendered.width(); ++x) {
                if (rendered.pixelColor(x, y) == background) {
                    continue;
                }
                min_x = std::min(min_x, x);
                max_x = std::max(max_x, x);
                min_y = std::min(min_y, y);
                max_y = std::max(max_y, y);
            }
        }
        REQUIRE(max_x >= min_x);
        REQUIRE(max_y >= min_y);
        return std::pair<double, double>{
            static_cast<double>(max_x - min_x + 1) / static_cast<double>(size.width()),
            static_cast<double>(max_y - min_y + 1) / static_cast<double>(size.height()),
        };
    };

    const auto cue_card = normalized_bounds(SlideTextMode::preview, QSize{316, 178});
    const auto program_preview = normalized_bounds(SlideTextMode::preview, QSize{245, 138});
    const auto audience_hd = normalized_bounds(SlideTextMode::audience, QSize{1920, 1080});
    const auto audience_window = normalized_bounds(SlideTextMode::audience, QSize{1024, 576});

    REQUIRE(std::abs(cue_card.first - audience_hd.first) < 0.04);
    REQUIRE(std::abs(cue_card.second - audience_hd.second) < 0.04);
    REQUIRE(std::abs(program_preview.first - audience_hd.first) < 0.04);
    REQUIRE(std::abs(program_preview.second - audience_hd.second) < 0.04);
    REQUIRE(std::abs(audience_window.first - audience_hd.first) < 0.04);
    REQUIRE(std::abs(audience_window.second - audience_hd.second) < 0.04);
}

TEST_CASE("slide previews fit multi-line lyrics inside compact cards without edge clipping") {
    ensure_qapplication();
    SlideRenderer renderer;
    renderer.set_content(SlideRenderData{
        QStringLiteral("O DIYOS IKAW\nANG TUNAY NA\nDAKILA SA\nMUNDO\nWALANG KATULAD"),
        {},
        FitMode::cover,
        true,
        false,
        SlideTextMode::preview,
        {},
        {},
    });

    const QColor background{QStringLiteral("#182337")};
    for (const QSize size : {QSize{160, 90}, QSize{220, 124}}) {
        QImage rendered{size, QImage::Format_ARGB32_Premultiplied};
        rendered.fill(background);
        QPainter painter{&rendered};
        renderer.paint(painter, rendered.rect());

        bool top_edge_clean = true;
        bool bottom_edge_clean = true;
        for (int x = 0; x < rendered.width(); ++x) {
            if (rendered.pixelColor(x, 0) != background || rendered.pixelColor(x, 1) != background) {
                top_edge_clean = false;
            }
            if (rendered.pixelColor(x, rendered.height() - 1) != background ||
                rendered.pixelColor(x, rendered.height() - 2) != background) {
                bottom_edge_clean = false;
            }
        }
        bool left_edge_clean = true;
        bool right_edge_clean = true;
        for (int y = 0; y < rendered.height(); ++y) {
            if (rendered.pixelColor(0, y) != background || rendered.pixelColor(1, y) != background) {
                left_edge_clean = false;
            }
            if (rendered.pixelColor(rendered.width() - 1, y) != background ||
                rendered.pixelColor(rendered.width() - 2, y) != background) {
                right_edge_clean = false;
            }
        }
        REQUIRE(top_edge_clean);
        REQUIRE(bottom_edge_clean);
        REQUIRE(left_edge_clean);
        REQUIRE(right_edge_clean);
    }
}

TEST_CASE("slide renderer honors explicit font size and alignment") {
    ensure_qapplication();
    SlideRenderer renderer;
    renderer.set_content(SlideRenderData{
        QStringLiteral("Styled lyric"),
        {},
        FitMode::cover,
        true,
        false,
        SlideTextMode::preview,
        {},
        SlideTextStyle{"", 72, false, true, SlideTextAlignment::left},
    });

    const QColor background{QStringLiteral("#182337")};
    QImage rendered{QSize{640, 360}, QImage::Format_ARGB32_Premultiplied};
    rendered.fill(background);
    QPainter painter{&rendered};
    renderer.paint(painter, rendered.rect());

    int min_x = rendered.width();
    for (int y = 0; y < rendered.height(); ++y) {
        for (int x = 0; x < rendered.width(); ++x) {
            if (rendered.pixelColor(x, y) != background) {
                min_x = std::min(min_x, x);
            }
        }
    }
    REQUIRE(min_x < 100);
}

TEST_CASE("resized audience output fits multi-line lyrics without edge clipping") {
    ensure_qapplication();
    AudienceOutput output;
    output.resize(480, 270);
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });
    output.set_live_text(QStringLiteral(
        "GINAWA MO'NG LAHAT\nPAG-IBIG MO AY TAPAT AT WAGAS\nDI MAGBABAGO\nAMING SANDIGAN"));

    QImage rendered{output.size(), QImage::Format_ARGB32_Premultiplied};
    rendered.fill(Qt::transparent);
    output.render(&rendered);

    const QColor background{QStringLiteral("#182337")};
    bool has_text = false;
    for (int y = 0; y < rendered.height(); ++y) {
        for (int x = 0; x < rendered.width(); ++x) {
            const bool on_border =
                x < 4 || x >= rendered.width() - 4 || y < 4 || y >= rendered.height() - 4;
            if (rendered.pixelColor(x, y) != background) {
                REQUIRE_FALSE(on_border);
                has_text = true;
            }
        }
    }
    REQUIRE(has_text);
}

TEST_CASE("slide renderer clips cover backgrounds strictly to the viewport") {
    ensure_qapplication();
    QTemporaryFile temporary;
    REQUIRE(temporary.open());
    QImage image{400, 400, QImage::Format_RGB32};
    image.fill(Qt::red);
    REQUIRE(image.save(temporary.fileName(), "PNG"));

    SlideRenderer renderer;
    renderer.set_content(SlideRenderData{
        {},
        temporary.fileName(),
        FitMode::cover,
        false,
        false,
        SlideTextMode::preview,
        {},
        {},
    });

    QImage canvas{240, 140, QImage::Format_ARGB32_Premultiplied};
    canvas.fill(Qt::black);
    QPainter painter{&canvas};
    renderer.paint(painter, QRect{20, 20, 160, 90});

    REQUIRE(canvas.pixelColor(10, 10) == QColor{Qt::black});
    REQUIRE(canvas.pixelColor(190, 115) == QColor{Qt::black});
    REQUIRE(canvas.pixelColor(100, 65).red() > 200);
}

TEST_CASE("slide renderer applies opacity without rebuilding slide content") {
    ensure_qapplication();
    QTemporaryFile temporary;
    REQUIRE(temporary.open());
    QImage image{100, 100, QImage::Format_RGB32};
    image.fill(Qt::red);
    REQUIRE(image.save(temporary.fileName(), "PNG"));

    SlideRenderer renderer;
    renderer.set_content(SlideRenderData{
        {},
        temporary.fileName(),
        FitMode::stretch,
        false,
        false,
        SlideTextMode::preview,
        {},
        {},
    });

    QImage canvas{100, 100, QImage::Format_ARGB32_Premultiplied};
    canvas.fill(Qt::black);
    QPainter painter{&canvas};
    renderer.paint(painter, canvas.rect(), SlidePaintTransform{0.5, 0.0, 0.0, 1.0});

    const auto center = canvas.pixelColor(50, 50);
    REQUIRE(center.red() > 100);
    REQUIRE(center.red() < 255);
    REQUIRE(center.green() < 100);
}

TEST_CASE("audience lyric layers are cached until content changes") {
    ensure_qapplication();
    SlideRenderer renderer;
    renderer.set_content(SlideRenderData{
        QStringLiteral("Cached lyrics"),
        {},
        FitMode::cover,
        true,
        false,
        SlideTextMode::audience,
        {},
        {},
    });

    QImage canvas{320, 180, QImage::Format_ARGB32_Premultiplied};
    canvas.fill(Qt::transparent);
    QPainter first_painter{&canvas};
    renderer.paint(first_painter, canvas.rect());
    REQUIRE(renderer.text_layer_rebuild_count() == 1);

    renderer.set_content(SlideRenderData{
        QStringLiteral("Cached lyrics"),
        {},
        FitMode::cover,
        true,
        false,
        SlideTextMode::audience,
        {},
        {},
    });
    QPainter second_painter{&canvas};
    renderer.paint(second_painter, canvas.rect());
    REQUIRE(renderer.text_layer_rebuild_count() == 1);

    renderer.set_content(SlideRenderData{
        QStringLiteral("New lyrics"),
        {},
        FitMode::cover,
        true,
        false,
        SlideTextMode::audience,
        {},
        {},
    });
    QPainter third_painter{&canvas};
    renderer.paint(third_painter, canvas.rect());
    REQUIRE(renderer.text_layer_rebuild_count() == 2);
}

TEST_CASE("slide renderer reuses a predecoded background image") {
    ensure_qapplication();
    QImage image{64, 64, QImage::Format_RGB32};
    image.fill(Qt::green);

    SlideRenderer renderer;
    renderer.set_content(SlideRenderData{
        {},
        {},
        FitMode::stretch,
        false,
        false,
        SlideTextMode::audience,
        image,
        {},
    });

    QImage canvas{100, 100, QImage::Format_ARGB32_Premultiplied};
    canvas.fill(Qt::black);
    QPainter painter{&canvas};
    renderer.paint(painter, canvas.rect());

    REQUIRE(canvas.pixelColor(50, 50).green() > 200);
    REQUIRE(canvas.pixelColor(50, 50).red() < 100);
}

TEST_CASE("audience output exposes one video pause control") {
    ensure_qapplication();
    AudienceOutput output;
    output.set_video_paused(true);
    REQUIRE(output.video_paused());
    output.set_video_paused(false);
    REQUIRE_FALSE(output.video_paused());
}

TEST_CASE("audience output defaults to instant lyric cuts") {
    ensure_qapplication();
    AudienceOutput output;
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });
    output.set_live_text(QStringLiteral("First slide"));
    output.set_live_text(QStringLiteral("Second slide"));

    REQUIRE_FALSE(output.lyrics_transition_active());
}

TEST_CASE("configured lyric transitions animate the first displayed lyric") {
    ensure_qapplication();
    AudienceOutput output;
    output.set_lyrics_transition(
        TransitionSpec{TransitionType::fade, std::chrono::milliseconds{400}});
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });

    output.set_live_text(QStringLiteral("First slide"));

    REQUIRE(output.lyrics_transition_active());
    output.present(ProgramState{ProgramMode::clear, std::nullopt});
    REQUIRE_FALSE(output.lyrics_transition_active());
}

TEST_CASE("configured lyric transitions re-enter when the slide text is unchanged") {
    ensure_qapplication();
    AudienceOutput output;
    output.set_lyrics_transition(
        TransitionSpec{TransitionType::fade, std::chrono::milliseconds{400}});

    output.set_live_text(QStringLiteral("First slide"));
    REQUIRE(output.lyrics_transition_active());

    output.set_live_text(QStringLiteral("First slide"));
    REQUIRE(output.lyrics_transition_active());
}

TEST_CASE("per-slide lyric transition overrides fall back to the global setting") {
    ensure_qapplication();
    AudienceOutput output;
    output.set_lyrics_transition(
        TransitionSpec{TransitionType::fade, std::chrono::milliseconds{400}});
    output.set_lyrics_transition_override(
        TransitionSpec{TransitionType::instant_cut, std::chrono::milliseconds{0}});
    output.set_live_text(QStringLiteral("Slide-specific cut"));
    REQUIRE_FALSE(output.lyrics_transition_active());

    output.set_lyrics_transition_override(std::nullopt);
    output.set_live_text(QStringLiteral("Global fade"));
    REQUIRE(output.lyrics_transition_active());
}

TEST_CASE("audience output interrupts a lyric transition for rapid slide changes") {
    ensure_qapplication();
    AudienceOutput output;
    output.set_lyrics_transition(
        TransitionSpec{TransitionType::crossfade, std::chrono::milliseconds{500}});
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });
    output.set_live_text(QStringLiteral("First slide"));
    output.set_live_text(QStringLiteral("Second slide"));
    REQUIRE(output.lyrics_transition_active());

    output.set_live_text(QStringLiteral("Third slide"));
    REQUIRE(output.lyrics_transition_active());
}

TEST_CASE("audience output records bounded lyric frame timings") {
    ensure_qapplication();
    AudienceOutput output;
    output.resize(320, 180);
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });
    output.set_live_text(QStringLiteral("Measured lyrics"));

    QImage rendered{output.size(), QImage::Format_ARGB32_Premultiplied};
    rendered.fill(Qt::transparent);
    output.render(&rendered);

    REQUIRE(output.render_metrics().frame_count >= 1);
    REQUIRE(output.render_metrics().frame_times.sample_count >= 1);
}

TEST_CASE("audience output decodes one bounded slide image and releases it") {
    ensure_qapplication();
    QTemporaryFile temporary;
    REQUIRE(temporary.open());
    QImage image{4000, 2000, QImage::Format_RGB32};
    image.fill(Qt::red);
    REQUIRE(image.save(temporary.fileName(), "PNG"));

    AudienceOutput output;
    REQUIRE(output.load_slide_image(temporary.fileName().toStdString()));
    REQUIRE(output.slide_image_loaded());
    output.clear_slide_image();
    REQUIRE_FALSE(output.slide_image_loaded());
}

TEST_CASE("audience output loads one loop video and releases it on clear") {
    ensure_qapplication();
    QTemporaryFile temporary;
    REQUIRE(temporary.open());
    temporary.write("not-a-real-video");
    temporary.flush();

    AudienceOutput output;
    REQUIRE(output.load_loop_video(temporary.fileName().toStdString()));
    REQUIRE(output.load_loop_video(temporary.fileName().toStdString()));
    REQUIRE(output.loop_video_loaded());
    REQUIRE(output.video_load_count() == 1);
    output.set_lyrics_transition(
        TransitionSpec{TransitionType::crossfade, std::chrono::milliseconds{300}});
    output.set_live_text(QStringLiteral("First lyrics"));
    output.set_live_text(QStringLiteral("Second lyrics"));
    REQUIRE(output.video_load_count() == 1);
    output.clear_loop_video();
    REQUIRE_FALSE(output.loop_video_loaded());
}

TEST_CASE("audience output rejects a missing loop-video path") {
    ensure_qapplication();
    AudienceOutput output;
    const auto result = output.load_loop_video("C:/does-not-exist/shekinah.mp4");
    REQUIRE_FALSE(result);
    REQUIRE(result.error().code == ErrorCode::io_failure);
}

TEST_CASE("audience output configures infinite video looping and renders lyrics over video frames") {
    ensure_qapplication();
    QTemporaryFile temporary;
    REQUIRE(temporary.open());
    temporary.write("not-a-real-video");
    temporary.flush();

    AudienceOutput output;
    output.resize(320, 180);
    auto* player = output.findChild<QMediaPlayer*>();
    auto* sink = output.findChild<QVideoSink*>();
    REQUIRE(player != nullptr);
    REQUIRE(sink != nullptr);
    REQUIRE(player->loops() == QMediaPlayer::Infinite);

    QImage preview_frame;
    output.set_video_preview_callback([&](QImage frame) { preview_frame = std::move(frame); });
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::song("song-a"), CueId{"slide-1"}},
    });
    REQUIRE(output.load_loop_video(temporary.fileName().toStdString(), FitMode::cover));
    REQUIRE(output.load_loop_video(temporary.fileName().toStdString(), FitMode::cover));
    REQUIRE(output.video_load_count() == 1);

    output.set_live_text(QStringLiteral("CLEAR TEXT"));
    QImage frame_image{320, 180, QImage::Format_ARGB32};
    frame_image.fill(Qt::green);
    emit sink->videoFrameChanged(QVideoFrame{frame_image});

    REQUIRE_FALSE(preview_frame.isNull());

    QImage rendered{output.size(), QImage::Format_ARGB32_Premultiplied};
    rendered.fill(Qt::black);
    output.render(&rendered);

    // Corner shows green video frame (text background is transparent), while center has white lyrics.
    REQUIRE(rendered.pixelColor(10, 10).green() > 200);
    REQUIRE(rendered.pixelColor(10, 10).red() < 50);

    bool saw_white_lyric = false;
    for (int y = 50; y < 130 && !saw_white_lyric; ++y) {
        for (int x = 80; x < 240; ++x) {
            const QColor c = rendered.pixelColor(x, y);
            if (c.red() > 220 && c.green() > 220 && c.blue() > 220) {
                saw_white_lyric = true;
                break;
            }
        }
    }
    REQUIRE(saw_white_lyric);
}

TEST_CASE("audience output switches smoothly between image and loop video") {
    ensure_qapplication();
    QTemporaryFile image_file{QStringLiteral("XXXXXX.png")};
    REQUIRE(image_file.open());
    QImage image{320, 180, QImage::Format_RGB32};
    image.fill(Qt::blue);
    REQUIRE(image.save(image_file.fileName(), "PNG"));

    QTemporaryFile video_file{QStringLiteral("XXXXXX.mp4")};
    REQUIRE(video_file.open());
    video_file.write("not-a-real-video");
    video_file.flush();

    AudienceOutput output;
    output.present(ProgramState{
        ProgramMode::cue,
        CueRef{ContentRef::media("m-1"), MediaCue::cue_id()},
    });
    REQUIRE(output.load_slide_image(image_file.fileName().toStdString()));
    REQUIRE(output.slide_image_loaded());

    REQUIRE(output.load_loop_video(video_file.fileName().toStdString()));
    REQUIRE(output.loop_video_loaded());
    REQUIRE_FALSE(output.slide_image_loaded());
}
