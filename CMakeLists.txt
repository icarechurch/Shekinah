cmake_minimum_required(VERSION 3.28)

project(Shekinah VERSION 0.1.1 LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/ArchitecturePolicy.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
elseif (MSVC)
    add_compile_options(/W4 /WX /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

shekinah_enforce_architecture()

add_custom_target(shekinah_hotspots
    COMMAND ${CMAKE_COMMAND}
        -DROOT=${PROJECT_SOURCE_DIR}
        -DLIMIT=500
        -P ${PROJECT_SOURCE_DIR}/cmake/report_hotspots.cmake
    VERBATIM
)

find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Widgets Network Multimedia MultimediaWidgets Test)
find_package(SQLite3 REQUIRED)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)
find_package(Catch2 3 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

include(CTest)
enable_testing()

add_executable(shekinah_app
    src/ui/app/main.cpp
)
if (WIN32)
    enable_language(RC)
    target_sources(shekinah_app PRIVATE assets/icons/shekinah.rc)
endif()
target_link_libraries(shekinah_app PRIVATE Qt6::Widgets Qt6::Multimedia shekinah_ui)

add_subdirectory(src/core/domain)
add_subdirectory(src/storage/sqlite)
add_subdirectory(src/media)
add_subdirectory(src/core/application)
add_subdirectory(src/remote)
add_subdirectory(src/ui)
add_subdirectory(tests)

add_executable(shekinah_n4000_bench
    tools/n4000_bench/main.cpp
)
target_link_libraries(shekinah_n4000_bench PRIVATE shekinah_application shekinah_media nlohmann_json::nlohmann_json)
target_compile_features(shekinah_n4000_bench PRIVATE cxx_std_20)
shekinah_enable_warnings(shekinah_n4000_bench)
