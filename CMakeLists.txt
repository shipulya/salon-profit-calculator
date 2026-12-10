cmake_minimum_required(VERSION 3.16)
project(salon LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB SALON_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(salon ${SALON_SOURCES})

if(MSVC)
    # исходные тексты и строки программы — в кодировке UTF-8
    target_compile_options(salon PRIVATE /utf-8 /W4 /EHsc)
    target_compile_definitions(salon PRIVATE _CRT_SECURE_NO_WARNINGS)
    set_property(TARGET salon PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    target_compile_options(salon PRIVATE -Wall -Wextra -pedantic)
    if(WIN32)   # MinGW: программа не должна зависеть от DLL компилятора
        target_link_options(salon PRIVATE -static)
    endif()
endif()

# исполняемый файл помещается в корень проекта, рядом с каталогом data
set_target_properties(salon PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_SOURCE_DIR}
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_SOURCE_DIR})
