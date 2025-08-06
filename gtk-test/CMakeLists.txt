cmake_minimum_required(VERSION 3.10)
project(GtkHelloWorld)

set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED gtk4)

add_executable(GtkHelloWorld main.cpp)
target_include_directories(GtkHelloWorld PRIVATE ${GTK4_INCLUDE_DIRS})
target_link_libraries(GtkHelloWorld PRIVATE ${GTK4_LIBRARIES})
target_compile_options(GtkHelloWorld PRIVATE ${GTK4_CFLAGS_OTHER})
