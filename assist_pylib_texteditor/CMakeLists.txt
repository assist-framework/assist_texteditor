cmake_minimum_required(VERSION 3.10)
project(assist_pylib_texteditor)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
        "src/*.h"
        "src/*.inl"
        )

file(GLOB_RECURSE SOURCE_FILES
        "src/*.cpp"
        )

find_package(assist_core REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_pylib REQUIRED)
find_package(assist_pylib_core REQUIRED)
find_package(assist_texteditor REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_core assist_imgui assist_pylib assist_pylib_core assist_texteditor)
#set_target_properties(${PROJECT_NAME} PROPERTIES LINKER_LANGUAGE CXX)

assist_create_autoload(${PROJECT_NAME}
    assist_imgui
    assist_pylib
    assist_pylib_core
    assist_texteditor
)
            
