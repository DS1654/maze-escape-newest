cmake_minimum_required(VERSION 3.11)
project(maze_escape_client C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------
# Raylib dependency (FetchContent fallback)
# ---------------------------
set(RAYLIB_VERSION 5.5)
find_package(raylib ${RAYLIB_VERSION} QUIET)

if (NOT raylib_FOUND)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
            raylib
            DOWNLOAD_EXTRACT_TIMESTAMP OFF
            URL https://github.com/raysan5/raylib/archive/refs/tags/${RAYLIB_VERSION}.tar.gz
    )

    set(FETCHCONTENT_QUIET NO)
    FetchContent_MakeAvailable(raylib)
endif()

# ---------------------------
# Executable (Windows klient)
# ---------------------------
add_executable(maze-escape-client
        src/main.c
        src/klient.c
        src/gui.c
        src/klient_vlakno.c
        shared/siet_win.c
)

target_include_directories(maze-escape-client PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/shared
)

target_link_libraries(maze-escape-client PRIVATE raylib)

# Winsock on Windows
if (WIN32)
    target_link_libraries(maze-escape-client PRIVATE ws2_32)
endif()

# Web Configurations (optional)
if (DEFINED PLATFORM AND PLATFORM STREQUAL "Web")
    set_target_properties(maze-escape-client PROPERTIES SUFFIX ".html")
    set(CMAKE_EXE_LINKER_FLAGS
            "${CMAKE_EXE_LINKER_FLAGS} -s USE_GLFW=3 -s ASSERTIONS=1 -s WASM=1 -s ASYNCIFY -s GL_ENABLE_GET_PROC_ADDRESS=1"
    )
endif()

if (APPLE)
    target_link_libraries(maze-escape-client PRIVATE "-framework IOKit")
    target_link_libraries(maze-escape-client PRIVATE "-framework Cocoa")
    target_link_libraries(maze-escape-client PRIVATE "-framework OpenGL")
endif()
