cmake_minimum_required(VERSION 3.15)
project(Xunfei_Web_TTS VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(yaml-cpp REQUIRED)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
)

# Source files
set(SOURCES
    src/main.cpp
)

# Header files
set(HEADERS
    include/xunfei_tts.h
)

# Create executable
add_executable(xunfei_tts_demo ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(xunfei_tts_demo
    yaml-cpp
)

# Installation
install(TARGETS xunfei_tts_demo DESTINATION bin)
install(FILES ${HEADERS} DESTINATION include)
install(PROGRAMS tts_helper.py DESTINATION bin)
