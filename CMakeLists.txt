cmake_minimum_required(VERSION 3.21)
project(PultOrganizatora VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

qt_add_executable(PultOrganizatora
    WIN32
    main.cpp
)

target_link_libraries(PultOrganizatora PRIVATE Qt6::Widgets)

if(MSVC)
    target_compile_options(PultOrganizatora PRIVATE /W4 /utf-8)
else()
    target_compile_options(PultOrganizatora PRIVATE -Wall -Wextra -Wpedantic)
endif()
