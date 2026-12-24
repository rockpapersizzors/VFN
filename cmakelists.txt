cmake_minimum_required(VERSION 3.16)
project(sw LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CURSES_NEED_NCURSES TRUE)
if(NOT APPLE)
  set(CURSES_NEED_WIDE TRUE)   # macOS's system ncurses already has wide support
endif()
find_package(Curses REQUIRED)

add_executable(swbin main.cpp)
target_include_directories(swbin PRIVATE ${CURSES_INCLUDE_DIRS})
target_link_libraries(swbin PRIVATE ${CURSES_LIBRARIES})
target_compile_options(swbin PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS swbin RUNTIME DESTINATION bin)