cmake_minimum_required(VERSION 3.15)
project(ProjetSyntheseImage C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(scene
  src/main.cpp
  src/shader.cpp
  src/boat.cpp
  src/mesh.cpp
  src/scene.cpp
  src/waves.cpp
  src/glad.c)

target_include_directories(scene PRIVATE
  include
  external            # <glm/glm.hpp>
  external/glfw/include)

# GLFW 3.5.1 precompile (Windows 64 bits)
set(GLFW_DIR ${CMAKE_SOURCE_DIR}/external/glfw)
if(MSVC)
  target_link_libraries(scene PRIVATE ${GLFW_DIR}/lib-vc2022/glfw3.lib opengl32)
  set_target_properties(scene PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT scene)
else()
  target_link_libraries(scene PRIVATE ${GLFW_DIR}/lib-mingw-w64/libglfw3.a opengl32 gdi32 -static)
endif()
