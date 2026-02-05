cmake_minimum_required(VERSION 3.21)
project(bh_sim C)

set(CMAKE_C_STANDARD 11)

# GLFW
add_subdirectory(external/glfw)

# Your executable (MUST come before target_* commands)
add_executable(bh_sim
        src/main.c
        src/glad.c
)

# Include paths
target_include_directories(bh_sim PRIVATE
        include
        external/glfw/include
)

# Link libraries
target_link_libraries(bh_sim
        glfw
        opengl32
)
file(COPY ${CMAKE_SOURCE_DIR}/shaders
        DESTINATION ${CMAKE_BINARY_DIR})
