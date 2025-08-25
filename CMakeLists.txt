# ititially copied from sdl wiki example
cmake_minimum_required(VERSION 3.5)
project(mygame)

#find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3-shared)
include(FetchContent)
FetchContent_Declare(
	SDL3
	#GIT_REPOSITORY https://github.com/google/googletest.git
	GIT_REPOSITORY https://github.com/libsdl-org/SDL.git 

#GIT_TAG        703bd9caab50b139428cea1aaff9974ebee5742e # release-1.10.0
	GIT_TAG       0e24267eb5712d87c6730d95fad257a43093219d # release 3.2.x tag on 25/8/2025

	#FIND_PACKAGE_ARGS REQUIRED CONFIG REQUIRED COMPONENTS SDL3-shared
)
FetchContent_MakeAvailable(SDL3)

add_library(imgui_lib STATIC imgui_stu.cpp)
#target_include_directories(imgui_lib PRIVATE extern/imgui extern/SDL3_includes)
target_link_libraries(imgui_lib PRIVATE SDL3::SDL3 m)

# Create your game executable target as usual
add_executable(mygame WIN32 stu.cpp)
target_include_directories(mygame PRIVATE extern/glad/include extern/imgui extern/SDL3_includes)
target_compile_options(mygame PRIVATE -Wall)
if(EMSCRIPTEN)
	#target_compile_options(mygame PRIVATE -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH)
	set_target_properties(mygame PROPERTIES LINK_FLAGS "-sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH")
	set(CMAKE_EXECUTABLE_SUFFIX ".html")
endif()
# Link to the actual SDL3 library.
target_link_libraries(mygame PRIVATE imgui_lib SDL3::SDL3 m)
