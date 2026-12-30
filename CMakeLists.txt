cmake_minimum_required(VERSION 3.16)
project(wind3d LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# FetchContent télécharge automatiquement les 4 dépendances lors de la configuration
include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4
  GIT_SHALLOW TRUE
)

FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG 1.0.1
  GIT_SHALLOW TRUE
)

FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG v1.92.5
  GIT_SHALLOW TRUE
)

FetchContent_Declare(
  miniaudio
  GIT_REPOSITORY https://github.com/mackron/miniaudio.git
  GIT_TAG 0.11.26
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(glfw glm imgui miniaudio)

# Librairie statique Dear ImGui (backends GLFW + OpenGL3)
add_library(imgui_lib STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_lib PUBLIC glfw)

add_executable(wind3d
  src/main.cpp
)

target_include_directories(wind3d PRIVATE
  src
  ${glm_SOURCE_DIR}
  ${miniaudio_SOURCE_DIR}
)

target_link_libraries(wind3d PRIVATE
  glfw
  imgui_lib
)

if(MSVC)
  target_compile_options(wind3d PRIVATE /utf-8 /O2 /W3 /D_CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(wind3d PRIVATE -O3 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
endif()

if(WIN32)
  target_link_libraries(wind3d PRIVATE opengl32 winmm)
elseif(APPLE)
  find_library(OPENGL_LIB OpenGL REQUIRED)
  find_library(COCOA_LIB Cocoa REQUIRED)
  find_library(IOKIT_LIB IOKit REQUIRED)
  find_library(COREVIDEO_LIB CoreVideo REQUIRED)
  find_library(COREAUDIO_LIB CoreAudio REQUIRED)
  find_library(AUDIOUNIT_LIB AudioUnit REQUIRED)
  find_library(CORESERVICES_LIB CoreServices REQUIRED)
  target_link_libraries(wind3d PRIVATE
    ${OPENGL_LIB}
    ${COCOA_LIB}
    ${IOKIT_LIB}
    ${COREVIDEO_LIB}
    ${COREAUDIO_LIB}
    ${AUDIOUNIT_LIB}
    ${CORESERVICES_LIB}
  )
else()
  find_package(OpenGL REQUIRED)
  find_package(Threads REQUIRED)
  target_link_libraries(wind3d PRIVATE OpenGL::GL Threads::Threads dl m)
endif()
