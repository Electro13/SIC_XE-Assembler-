cmake_minimum_required(VERSION 3.16)

set(CXX_STANDARD 17)

project(SICXEASSEMBLER)

# MY_SOURCES is defined to be a list of all the source files
# DON'T ADD THE SOURCES BY HAND, they are already added with this macro
file(GLOB_RECURSE MY_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable("${CMAKE_PROJECT_NAME}")

set_property(TARGET "${CMAKE_PROJECT_NAME}" PROPERTY CXX_STANDARD 17)
set_property(TARGET "${CMAKE_PROJECT_NAME}" PROPERTY C_STANDARD_REQUIRED ON)

target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC MAP_UINT=8)

#add option to debug asserts.
target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC PRODUCTION_BUILD=0) 
target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC DEVELOPMENT_BUILD=1)

target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC FILES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/")

target_sources("${CMAKE_PROJECT_NAME}" PRIVATE ${MY_SOURCES})

#force remove unicode
if (MSVC)
    target_compile_options("${CMAKE_PROJECT_NAME}" PRIVATE /UUNICODE /U_UNICODE)
else()
    target_compile_options("${CMAKE_PROJECT_NAME}" PRIVATE -UUNICODE -U_UNICODE)
endif()

target_include_directories("${CMAKE_PROJECT_NAME}" PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include/")
