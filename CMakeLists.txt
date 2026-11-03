cmake_minimum_required(VERSION 3.16)
project(RayTracing VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenMP REQUIRED)

find_package(SFML COMPONENTS Graphics Window System QUIET)
if(NOT SFML_FOUND)
    find_package(SFML COMPONENTS graphics window system REQUIRED)
endif()

file(GLOB SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(RayTracing ${SOURCES})

target_include_directories(RayTracing PRIVATE src)

if(TARGET SFML::Graphics)
    target_link_libraries(RayTracing PRIVATE SFML::Graphics SFML::Window SFML::System)
else()
    target_include_directories(RayTracing PRIVATE ${SFML_INCLUDE_DIR})
    target_link_libraries(RayTracing PRIVATE ${SFML_LIBRARIES})
endif()

target_link_libraries(RayTracing PRIVATE OpenMP::OpenMP_CXX)

target_compile_options(RayTracing PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

install(TARGETS RayTracing DESTINATION bin)
