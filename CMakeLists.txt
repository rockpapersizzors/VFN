cmake_minimum_required(VERSION 3.16)
project(vfn LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CURSES_NEED_NCURSES TRUE)
if(NOT APPLE)
  set(CURSES_NEED_WIDE TRUE)
endif()
find_package(Curses REQUIRED)

add_executable(vfn main.cpp)
target_include_directories(vfn PRIVATE ${CURSES_INCLUDE_DIRS})
target_link_libraries(vfn PRIVATE ${CURSES_LIBRARIES})
target_compile_options(vfn PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS vfn RUNTIME DESTINATION bin)
