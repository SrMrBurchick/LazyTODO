cmake_minimum_required(VERSION 3.20)

project(LazyTODOCore LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Private/*.cpp"
)

add_library(LazyTODOCore STATIC
    ${CORE_SOURCES}
)

add_library(LazyTODO::Core ALIAS LazyTODOCore)

target_include_directories(LazyTODOCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Source/Public"
)

target_compile_features(LazyTODOCore
    PUBLIC
        cxx_std_23
)
