add_library(shekinah_media STATIC
    audience_lyrics_overlay.cpp
    audience_lyrics_overlay.hpp
    audience_output_shared_resources.hpp
    audience_video_output.cpp
    audience_video_output.hpp
    decoded_image_cache.cpp
    audience_output.cpp
    audience_output_media.cpp
    audience_output_rendering.cpp
    image_cache.cpp
    low_end_profile.cpp
    memory_diagnostics.cpp
    include/shekinah/media/media_cache.hpp
    performance_profile.cpp
    render_metrics.cpp
    video_playback.cpp
    video_thumbnail.cpp
    slide_renderer.cpp
    slide_renderer_background.cpp
    slide_renderer_background.hpp
    slide_renderer_geometry.hpp
    slide_renderer_text.cpp
    slide_renderer_text.hpp
    transition.cpp
    transition_effects.cpp
)

target_include_directories(shekinah_media
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(shekinah_media PUBLIC shekinah_domain Qt6::Widgets Qt6::Multimedia Qt6::MultimediaWidgets)
if (WIN32)
    target_link_libraries(shekinah_media PUBLIC psapi)
endif()
target_compile_features(shekinah_media PUBLIC cxx_std_20)
shekinah_enable_warnings(shekinah_media)
