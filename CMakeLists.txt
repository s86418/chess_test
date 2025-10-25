cmake_minimum_required(VERSION 3.16)
project(ChessGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SFML_DIR "C:/Program Files/SFML-2.6.2/lib/cmake/SFML")

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

add_executable(ChessGame main.cpp Engine.cpp algorithm.cpp zobrist.cpp)

target_include_directories(ChessGame PRIVATE ${SFML_INCLUDE_DIRS})

target_link_libraries(ChessGame
    PRIVATE
    sfml-graphics
    sfml-window
    sfml-system
)

file(COPY images DESTINATION ${CMAKE_BINARY_DIR})

set_target_properties(ChessGame PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(ChessGame PRIVATE /Zi)
endif()

if(WIN32)
    if(EXISTS "C:/Program Files/SFML-2.6.2/bin")
        file(GLOB SFML_DLLS "C:/Program Files/SFML-2.6.2/bin/*.dll")
        file(COPY ${SFML_DLLS} DESTINATION ${CMAKE_BINARY_DIR})
    endif()
endif()
