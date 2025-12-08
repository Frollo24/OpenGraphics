cmake_minimum_required(VERSION 3.28)
project(Sandbox LANGUAGES C CXX)

set(TARGET Sandbox)
file(GLOB_RECURSE SRC_FILES "src/*.cpp" "src/*.h")

add_executable(${TARGET} ${SRC_FILES})
target_include_directories(${TARGET} PUBLIC "${PROJECT_SOURCE_DIR}/OpenEngine/src")

target_link_libraries(${TARGET} PUBLIC OpenEngine)

# Checked on every build (POST_BUILD would only run when Sandbox is linked again), but only changed files are copied
add_custom_target(SandboxAssets
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${CMAKE_SOURCE_DIR}/Sandbox/assets/"
        "${CMAKE_BINARY_DIR}/Sandbox/assets/"
        COMMENT "Updating Sandbox assets")
add_dependencies(${TARGET} SandboxAssets)
