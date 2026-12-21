cmake_minimum_required(VERSION 3.18)
project(GodotWebm LANGUAGES CXX)

option(DEBUG "Adds debug flags" OFF)

add_executable(out)
target_sources(out
    PRIVATE
        src/main.cpp
        src/read_handler.cpp
        src/decode_handler_vpx.cpp
        src/audio/audio_decode_handler_vorbis.cpp
        src/audio/audio_decode_handler_opus.cpp
)
target_include_directories(out
    PRIVATE thirdparty/include
)
target_link_directories(out
    PRIVATE thirdparty/lib
)
target_link_libraries(out
    PRIVATE webm vpx opus vorbis ogg m SDL3 SDL3_ttf
)

target_compile_options(out
    PRIVATE -Wall
)
if(DEBUG)
    target_compile_options(out
        PRIVATE -g -fsanitize=address
    )
    target_link_options(out
        PRIVATE -fsanitize=address
    )
endif()

set_target_properties(out PROPERTIES INSTALL_RPATH "$ORIGIN")
install(TARGETS out DESTINATION bin)


add_executable(out_cli)
target_sources(out_cli
    PRIVATE
        src/main_cli.cpp
        src/read_handler.cpp
        src/decode_handler_vpx.cpp
        src/audio/audio_decode_handler_vorbis.cpp
        src/audio/audio_decode_handler_opus.cpp
)
target_include_directories(out_cli
    PRIVATE thirdparty/include
)
target_link_directories(out_cli
    PRIVATE thirdparty/lib
)
target_link_libraries(out_cli
    PRIVATE webm vpx opus vorbis ogg m
)

target_compile_options(out_cli
    PRIVATE -Wall
)
if(DEBUG)
    target_compile_options(out_cli
        PRIVATE -g -fsanitize=address
    )
    target_link_options(out_cli
        PRIVATE -fsanitize=address
    )
endif()

set_target_properties(out_cli PROPERTIES INSTALL_RPATH "$ORIGIN")
install(TARGETS out_cli DESTINATION bin)
