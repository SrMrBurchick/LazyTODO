
function(sql_to_pascal INPUT OUTPUT)
    string(REPLACE "_" ";" WORDS "${INPUT}")
    set(RESULT "")

    foreach(WORD IN LISTS WORDS)
        if(WORD STREQUAL "")
            continue()
        endif()

        string(SUBSTRING "${WORD}" 0 1 FIRST)
        string(SUBSTRING "${WORD}" 1 -1 REST)
        string(TOUPPER "${FIRST}" FIRST)
        string(TOLOWER "${REST}" REST)

        string(APPEND RESULT "${FIRST}${REST}")
    endforeach()

    set(${OUTPUT} "${RESULT}" PARENT_SCOPE)
endfunction()


function(target_embed_sql TARGET)
    set(SQL_ROOT "${PROJECT_SOURCE_DIR}/Source/SQL")
    set(OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(OUTPUT_FILE "${OUTPUT_DIR}/SQLQueries.hpp")

    file(MAKE_DIRECTORY "${OUTPUT_DIR}")

    file(GLOB_RECURSE SQL_FILES
        CONFIGURE_DEPENDS
        RELATIVE "${SQL_ROOT}"
        "${SQL_ROOT}/*.sql"
    )

    list(SORT SQL_FILES)

    set(CONTENT
"#pragma once

#include <string_view>

namespace SQL::Scripts {
"
    )

    # Embed SQL files
    foreach(SQL_FILE IN LISTS SQL_FILES)
        set(SQL_PATH "${SQL_ROOT}/${SQL_FILE}")

        set_property(DIRECTORY APPEND PROPERTY
            CMAKE_CONFIGURE_DEPENDS "${SQL_PATH}"
        )

        file(READ "${SQL_PATH}" SQL_CONTENT)

        string(REPLACE "/" ";" PARTS "${SQL_FILE}")
        list(POP_BACK PARTS FILE_NAME)

        get_filename_component(FILE_STEM "${FILE_NAME}" NAME_WE)
        sql_to_pascal("${FILE_STEM}" CONSTANT_NAME)

        list(LENGTH PARTS PART_COUNT)

        # Root files inside a database directory:
        # SQLite/tables.sql -> SQLite::Definitions::Tables
        if(PART_COUNT EQUAL 1)
            list(APPEND PARTS "Definitions")
        endif()

        set(NAMESPACE_PATH "")
        set(CLOSING_NAMESPACES "")

        foreach(PART IN LISTS PARTS)
            sql_to_pascal("${PART}" NS_NAME)

            string(APPEND NAMESPACE_PATH "::${NS_NAME}")

            string(PREPEND CLOSING_NAMESPACES
                "} // namespace ${NS_NAME}\n"
            )
        endforeach()

        string(FIND "${SQL_CONTENT}" ")LAZYSQL\"" POS)

        if(NOT POS EQUAL -1)
            message(FATAL_ERROR
                "SQL delimiter collision: ${SQL_FILE}"
            )
        endif()

        string(APPEND CONTENT
            "\n// ${SQL_FILE}\n"
        )

        foreach(PART IN LISTS PARTS)
            sql_to_pascal("${PART}" NS_NAME)
            string(APPEND CONTENT "namespace ${NS_NAME} {\n")
        endforeach()

        string(APPEND CONTENT
            "inline constexpr std::string_view ${CONSTANT_NAME} = "
            "R\"LAZYSQL(${SQL_CONTENT})LAZYSQL\";\n"
            "${CLOSING_NAMESPACES}"
        )
    endforeach()

    string(APPEND CONTENT
        "\n} // namespace SQL::Scripts\n\n"
    )

    # SQLite View names
    string(APPEND CONTENT
        "namespace SQL::SQLite::ViewNames {\n"
    )

    set(SQL_VIEW_NAMES
        "GetNonProjectTasks|v_GetNonProjectTasks"
        "GetProjectTasks|v_GetProjectsTasks"
        "GetSubTasks|v_GetSubTasks"
        "GetProjects|v_GetProjects"
    )

    foreach(VIEW IN LISTS SQL_VIEW_NAMES)
        string(REPLACE "|" ";" PAIR "${VIEW}")

        list(GET PAIR 0 NAME)
        list(GET PAIR 1 VALUE)

        string(APPEND CONTENT
            "inline constexpr std::string_view ${NAME} = \"${VALUE}\";\n"
        )
    endforeach()

    string(APPEND CONTENT
        "} // namespace SQL::SQLite::ViewNames\n"
    )

    # Update generated header only when content changes
    set(TEMP_FILE "${OUTPUT_DIR}/SQLQueries.tmp.hpp")

    file(WRITE "${TEMP_FILE}" "${CONTENT}")

    configure_file(
        "${TEMP_FILE}"
        "${OUTPUT_FILE}"
        COPYONLY
    )

    target_include_directories(
        ${TARGET}
        PRIVATE "${OUTPUT_DIR}"
    )
endfunction()
