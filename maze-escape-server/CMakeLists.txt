cmake_minimum_required(VERSION 3.10)
project(maze_escape_server C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(server
        src/main.c
        src/server.c
        src/hra.c
        src/mapy.c
        src/konzola.c
        shared/siet_posix.c
)

target_include_directories(server PRIVATE
        include
        shared
)

# sqrtf -> math library
target_link_libraries(server m)




