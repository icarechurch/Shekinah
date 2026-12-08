add_library(shekinah_remote STATIC
    remote_control_server.cpp
    include/shekinah/remote/remote_control_server.hpp
)

target_include_directories(shekinah_remote
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(shekinah_remote
    PUBLIC
        shekinah_domain
        Qt6::Network
        nlohmann_json::nlohmann_json
)

target_compile_features(shekinah_remote PUBLIC cxx_std_20)
shekinah_enable_warnings(shekinah_remote)
