cmake_minimum_required(VERSION 3.10)
project(cppapp)
set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED gtk4)

find_package(Boost REQUIRED COMPONENTS system)
pkg_check_modules(GTK REQUIRED gtkmm-3.0)
include_directories(${Boost_INCLUDE_DIRS})

add_executable(server server/server.cpp)
add_executable(client client/client.cpp)

target_include_directories(client PRIVATE ${GTK4_INCLUDE_DIRS})

target_link_libraries( server PRIVATE ${Boost_LIBRARIES} pthread crypto)
target_link_libraries( client PRIVATE ${Boost_LIBRARIES} pthread sqlite3 crypto ${GTK4_LIBRARIES})

target_compile_options(client PRIVATE ${GTK4_CFLAGS_OTHER})
