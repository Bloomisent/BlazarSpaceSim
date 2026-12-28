cmake_minimum_required(VERSION 3.16)
project(BlazarSpaceSimulator CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find the pre-installed Raylib package
find_package(raylib REQUIRED)

# Create the executable from the repository's source files
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/isrc/config.cpp
    src/isrc/types.cpp
    src/isrc/tween.cpp
    src/isrc/utilities.cpp
    src/isrc/core/spacemath.cpp
    src/isrc/core/chunk.cpp
    src/isrc/modules/inspector.cpp
    src/isrc/modules/spawn.cpp
)

# Link Raylib to the executable
target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

# Copy the resources folder to the build output directory so relative asset paths work
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/resources DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

# Platform-specific system libraries often needed for static Raylib builds
if(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework IOKit"
        "-framework Cocoa"
        "-framework OpenGL"
    )
elseif(UNIX)
    target_link_libraries(${PROJECT_NAME} PRIVATE m pthread dl rt X11)
endif()
