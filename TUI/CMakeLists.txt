cmake_minimum_required(VERSION 3.20)

project("LazyTODO")

include_directories(./Sources/Public/)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_CXX_STANDARD 23)

#Core
add_subdirectory(
	${CMAKE_CURRENT_SOURCE_DIR}/../Core
	${CMAKE_BINARY_DIR}/Core
)

# Libraries
include(FetchContent)
set(FTXUI_ENABLE_INSTALL OFF CACHE BOOL "Do not install FTXUI development files" FORCE)
set(JSON_Install OFF CACHE BOOL "Do not install JSON development files" FORCE)
FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/ftxui
  GIT_TAG v7.0.3
)
FetchContent_MakeAvailable(ftxui)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.12.0
)
FetchContent_MakeAvailable(nlohmann_json)


# Automatically discover all .cpp files
file(GLOB_RECURSE CPP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Private/*.cpp"
)

# Create executable
add_executable(${PROJECT_NAME} ${CPP_SOURCES})
set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME lazytodo)
include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT Runtime)
if(WIN32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(${PROJECT_NAME} PRIVATE shell32 ole32 uuid)
    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
        set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION "${CMAKE_INSTALL_BINDIR}")
        set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT Runtime)
        include(InstallRequiredSystemLibraries)
    endif()
endif()

# Public headers
target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Public"
)

file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Sources/Public/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Sources/Public/*.inl"
)

FetchContent_Declare(
    sqlite
    URL https://www.sqlite.org/2026/sqlite-amalgamation-3540100.zip
)

FetchContent_MakeAvailable(sqlite)

add_library(sqlite3 STATIC
    ${sqlite_SOURCE_DIR}/sqlite3.c
)

target_include_directories(sqlite3
    PUBLIC
        ${sqlite_SOURCE_DIR}
)
add_library(SQLite::SQLite3 ALIAS sqlite3)
target_link_libraries(${PROJECT_NAME} PRIVATE LazyTODO::Core ftxui::ftxui SQLite::SQLite3 nlohmann_json::nlohmann_json)


include(cmake/SQL.cmake)
target_embed_sql(LazyTODO)

add_executable(LazyTODOListViewDemo EXCLUDE_FROM_ALL Demo/ListViewDemo.cpp)
target_include_directories(LazyTODOListViewDemo PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source/Public")
target_link_libraries(LazyTODOListViewDemo PRIVATE ftxui::ftxui)

include(CTest)
if(BUILD_TESTING)
    add_executable(LazyTODOApplicationPathsTests EXCLUDE_FROM_ALL
        Tests/ApplicationPathsTest.cpp
        Source/Private/TUI/Utils/ApplicationPaths.cpp
        Source/Private/TUI/Serrialization/JSONSerrializer.cpp
        Source/Private/TUI/System/Logger.cpp)
    target_include_directories(LazyTODOApplicationPathsTests PRIVATE Source/Public)
    target_link_libraries(LazyTODOApplicationPathsTests PRIVATE LazyTODO::Core nlohmann_json::nlohmann_json)
    if(WIN32)
        target_link_libraries(LazyTODOApplicationPathsTests PRIVATE shell32 ole32 uuid)
        target_compile_definitions(LazyTODOApplicationPathsTests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
        if(MSVC)
            target_compile_options(LazyTODOApplicationPathsTests PRIVATE /utf-8)
        endif()
    endif()
    add_test(NAME ApplicationPaths COMMAND LazyTODOApplicationPathsTests)
endif()
