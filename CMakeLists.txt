# ititially copied from sdl wiki example
cmake_minimum_required(VERSION 3.5)
project(mygame)

option(USE_SDL3_SYSTEM "Link against system sdl library" ON)
if(EMSCRIPTEN)
	set(USE_SDL3_SYSTEM OFF)
endif()

if(USE_SDL3_SYSTEM)
find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3-shared)
else()
include(FetchContent)
FetchContent_Declare(
	SDL3
	GIT_REPOSITORY https://github.com/libsdl-org/SDL.git 
	GIT_TAG       0e24267eb5712d87c6730d95fad257a43093219d # release 3.2.x tag on 25/8/2025
)
FetchContent_MakeAvailable(SDL3)
endif()

add_library(imgui_lib STATIC imgui_stu.cpp)
target_link_libraries(imgui_lib PRIVATE SDL3::SDL3 m)

add_executable(mygame WIN32 stu.cpp)
target_include_directories(mygame PRIVATE extern/glad/include extern/imgui extern/SDL3_includes)
target_compile_options(mygame PRIVATE -Wall)
if(EMSCRIPTEN)
	set_target_properties(mygame PROPERTIES LINK_FLAGS "-sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH")
	set(CMAKE_EXECUTABLE_SUFFIX ".html")
endif()
target_link_libraries(mygame PRIVATE imgui_lib SDL3::SDL3 m)
