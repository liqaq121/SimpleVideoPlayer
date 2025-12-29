cmake_minimum_required (VERSION 3.8)

project(VideoPlayer)

find_package(Qt5 COMPONENTS Core Widgets REQUIRED)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOMOC ON)

file(GLOB_RECURSE SRC 
    ${CMAKE_CURRENT_SOURCE_DIR}/*
)

add_executable (${PROJECT_NAME}
${SRC}
)

target_link_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/ffmpeg/lib)
target_link_libraries(${PROJECT_NAME} PRIVATE 
avformat
avcodec
avutil
swresample
swscale
avfilter
Qt5::Widgets
)

set(Include_Dirs 
${CMAKE_SOURCE_DIR}/ffmpeg/include
)

target_include_directories(${PROJECT_NAME} PRIVATE ${Include_Dirs})