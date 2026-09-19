cmake_minimum_required(VERSION 3.10)
project(ImGuiColorTextEdit)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)
add_definitions(-w)
 
include_directories(ImGuiColorTextEdit/)

list(APPEND HEADER_FILES
        ImGuiColorTextEdit/TextEditor.h
)


list(APPEND SOURCE_FILES
        ImGuiColorTextEdit/TextEditor.cpp
)


find_package(imgui REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} imgui)

assist_create_autoload(${PROJECT_NAME})
