cmake_minimum_required(VERSION 3.15)
project(cpp-onvif-web CXX)

INCLUDE(${PROJECT_SOURCE_DIR}/cmake/import_comm.cmake)

if (OS_NAME STREQUAL "manjaro")
    include_directories(${PROJECT_SOURCE_DIR}/3rd/manjaro/include)
    LINK_DIRECTORIES(${PROJECT_SOURCE_DIR}/3rd/manjaro/lib)
    set(Drogon_DIR ${PROJECT_SOURCE_DIR}/3rd/manjaro/lib/cmake/Drogon)
    set(Trantor_DIR ${PROJECT_SOURCE_DIR}/3rd/manjaro/lib/cmake/Trantor)
ELSEIF (OS_NAME STREQUAL "debian12")
    LINK_DIRECTORIES(${PROJECT_SOURCE_DIR}/3rd/debian12/lib)
    set(Drogon_DIR ${PROJECT_SOURCE_DIR}/3rd/debian12/lib/cmake/Drogon)
    set(Trantor_DIR ${PROJECT_SOURCE_DIR}/3rd/debian12/lib/cmake/Trantor)
endif ()
set(LIBS onvif)
MESSAGE(STATUS "LIBS: " ${LIBS})

include(CheckIncludeFileCXX)

check_include_file_cxx(any HAS_ANY)
check_include_file_cxx(string_view HAS_STRING_VIEW)
check_include_file_cxx(coroutine HAS_COROUTINE)
if (NOT "${CMAKE_CXX_STANDARD}" STREQUAL "")
    # Do nothing
elseif (HAS_ANY AND HAS_STRING_VIEW AND HAS_COROUTINE)
    set(CMAKE_CXX_STANDARD 20)
elseif (HAS_ANY AND HAS_STRING_VIEW)
    set(CMAKE_CXX_STANDARD 17)
else ()
    set(CMAKE_CXX_STANDARD 14)
endif ()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(${PROJECT_NAME} main.cc)
#add_executable(test ${PROJECT_SOURCE_DIR}/test/test_main.cc)

find_package(Drogon CONFIG REQUIRED)

MESSAGE(STATUS "LIBS ${LIBS}" )
target_link_libraries(${PROJECT_NAME} PRIVATE ${LIBS} Drogon::Drogon Trantor::Trantor )

if (CMAKE_CXX_STANDARD LESS 17)
    message(FATAL_ERROR "c++17 or higher is required")
elseif (CMAKE_CXX_STANDARD LESS 20)
    message(STATUS "use c++17")
else ()
    message(STATUS "use c++20")
endif ()

aux_source_directory(controllers CTL_SRC)
aux_source_directory(filters FILTER_SRC)
aux_source_directory(plugins PLUGIN_SRC)
aux_source_directory(models MODEL_SRC)
aux_source_directory(items ITEMS_SRC)

target_include_directories(${PROJECT_NAME}
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins
        ${CMAKE_CURRENT_SOURCE_DIR}/controllers
        ${CMAKE_CURRENT_SOURCE_DIR}/models
        ${CMAKE_CURRENT_SOURCE_DIR}/items)
target_sources(${PROJECT_NAME}
        PRIVATE
        ${SRC_DIR}
        ${CTL_SRC}
        ${FILTER_SRC}
        ${PLUGIN_SRC}
        ${MODEL_SRC}
        ${ITEMS_SRC}
)

INSTALL(FILES
        ${PROJECT_SOURCE_DIR}/config.json
        DESTINATION ${OUTPUT_WEB_DIR}
        RENAME config.json.template
)

INSTALL(FILES
        ${PROJECT_SOURCE_DIR}/start-web.sh
        DESTINATION ${OUTPUT_WEB_DIR}
        PERMISSIONS OWNER_EXECUTE OWNER_WRITE OWNER_READ
        GROUP_EXECUTE GROUP_READ
        WORLD_EXECUTE WORLD_READ
)

INSTALL(FILES
        ${PROJECT_SOURCE_DIR}/docs/api.html
        DESTINATION ${OUTPUT_WEB_STATIC_DIR}
)

INSTALL(FILES
        ${PROJECT_SOURCE_DIR}/docs/部署说明.md
        DESTINATION ${OUTPUT_WEB_DIR}
)

INSTALL(
        TARGETS ${PROJECT_NAME}
        RUNTIME DESTINATION ${OUTPUT_WEB_DIR}
        PERMISSIONS OWNER_EXECUTE OWNER_WRITE OWNER_READ
        GROUP_EXECUTE GROUP_READ
        WORLD_EXECUTE WORLD_READ
)