cmake_minimum_required(VERSION 3.20)

project("LazyTODO")

include_directories(./Sources/Public/)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_CXX_STANDARD 23)

#Core
add_subdirectory(
	${CMAKE_SOURCE_DIR}/../Core
	${CMAKE_BINARY_DIR}/Core
)

# Libraries
include(FetchContent)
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


# Defines
add_compile_definitions(DEFAULT_DATABASE="LazyTODO.db")
add_compile_definitions(DEFAULT_CONFIG="LazyTODO.conf.json")

include(cmake/SQL.cmake)
target_embed_sql(LazyTODO)

add_executable(LazyTODOListViewDemo EXCLUDE_FROM_ALL Demo/ListViewDemo.cpp)
target_include_directories(LazyTODOListViewDemo PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source/Public")
target_link_libraries(LazyTODOListViewDemo PRIVATE ftxui::ftxui)
