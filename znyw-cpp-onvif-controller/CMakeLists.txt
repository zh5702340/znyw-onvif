cmake_minimum_required(VERSION 3.18)

project(cpp-onvif-controller)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON) # 可选，但推荐
set(CMAKE_BUILD_TYPE Release)

# 导入 comm 设置
INCLUDE(cmake/import_comm.cmake)

# Mine
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/src)
AUX_SOURCE_DIRECTORY(${PROJECT_SOURCE_DIR}/src SRC_LIST)

#comm
INCLUDE_DIRECTORIES(${IPI_COMM}/onvif)


IF (MSVC)
    MESSAGE("MSVC")
    add_compile_options(/utf-8)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
    set(GSOAP_WIN_LIBS ws2_32 crypt32 advapi32 user32 gdi32) # 提前定义好
ENDIF ()

# 第三方
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/3rd/include)
AUX_SOURCE_DIRECTORY(${PROJECT_SOURCE_DIR}/3rd/src 3RD_SRC_LIST)

IF (OS_NAME STREQUAL "manjaro")
    LINK_DIRECTORIES(${IPI_COMM}/3rd/libs/manjaro)
    set(LIBS ssl crypto)
ELSEIF (OS_NAME STREQUAL "debian11")
    LINK_DIRECTORIES(${IPI_COMM}/3rd/libs/debian11)
    set(LIBS ssl crypto)
ELSEIF (OS_NAME STREQUAL "debian12")
    LINK_DIRECTORIES(${IPI_COMM}/3rd/libs/debian12)
    set(LIBS ssl crypto)
ELSEIF (OS_NAME STREQUAL "Windows")
    INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/3rd/include_win)
    LINK_DIRECTORIES(${IPI_COMM}/3rd/libs/win)
    set(OPENSSLLIBS ${IPI_COMM}/3rd/libs/win/libssl_static.lib ${IPI_COMM}/3rd/libs/win/libcrypto_static.lib)
    set(LIBS gsoap++ gsoapck++ gsoapssl++)
ENDIF (OS_NAME STREQUAL "manjaro")


# 静态库
add_library(onvif_static STATIC ${3RD_SRC_LIST} ${SRC_LIST})
target_compile_definitions(onvif_static PRIVATE WITH_OPENSSL WITH_DOM)
IF (OS_NAME STREQUAL "Windows")
    target_compile_options(onvif_static PRIVATE "/bigobj")
    target_compile_options(onvif_static PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    target_link_libraries(onvif_static ${LIBS} ${GSOAP_WIN_LIBS} ${OPENSSLLIBS})
ELSE ()
    target_link_libraries(onvif_static ${LIBS})
ENDIF (OS_NAME STREQUAL "Windows")
set_target_properties(onvif_static PROPERTIES OUTPUT_NAME "onvif")


# 动态库
add_library(onvif_shared SHARED ${3RD_SRC_LIST} ${SRC_LIST})
target_compile_definitions(onvif_shared PRIVATE WITH_OPENSSL WITH_DOM)
IF (OS_NAME STREQUAL "Windows")
    target_compile_options(onvif_shared PRIVATE "/bigobj")
    target_link_libraries(onvif_shared ${LIBS} ${GSOAP_WIN_LIBS} ${OPENSSLLIBS})
    set_target_properties(onvif_shared PROPERTIES OUTPUT_NAME "donvif")
ELSE ()
    target_link_libraries(onvif_shared ${LIBS})
    set_target_properties(onvif_shared PROPERTIES OUTPUT_NAME "onvif")
    # 监测内存泄露
#    target_compile_options(onvif_shared PRIVATE -fsanitize=address -g)
#    target_link_options(onvif_shared PRIVATE -fsanitize=address)
ENDIF (OS_NAME STREQUAL "Windows")

# 可执行文件
#MESSAGE(STATUS "OS_NAME: " ${OS_NAME})
#IF (OS_NAME STREQUAL "Windows")
#ELSEIF (OS_NAME STREQUAL "manjaro")
#    add_executable(test-onvif ${PROJECT_SOURCE_DIR}/test/test-onvif.cpp)
#    TARGET_LINK_LIBRARIES(test-onvif ${PROJECT_SOURCE_DIR}/cmake-build-release/libonvif.so opencv_world)
#
##    add_executable(test-onvif ${PROJECT_SOURCE_DIR}/test/test-onvif.cpp ${3RD_SRC_LIST} ${SRC_LIST})
##    TARGET_LINK_LIBRARIES(test-onvif ${LIBS} ${PROJECT_SOURCE_DIR}/cmake-build-release/libonvif.so opencv_world)
##    target_compile_definitions(test-onvif PRIVATE WITH_OPENSSL WITH_DOM)
#
#    add_executable(test-abi ${PROJECT_SOURCE_DIR}/test/test-abi.cpp)
#    add_executable(test-nvr ${PROJECT_SOURCE_DIR}/test/test-nvr.cpp)
#
#    add_executable(test-onvif-check ${PROJECT_SOURCE_DIR}/test/test-onvif-check.cpp)
##    TARGET_LINK_LIBRARIES(test-onvif-check ${LIBS})
#
#    add_executable(test-abort ${PROJECT_SOURCE_DIR}/test/test-abort.cpp)
#
#    TARGET_LINK_LIBRARIES(test-abi ${PROJECT_SOURCE_DIR}/cmake-build-release/libonvif.so pthread)
#    TARGET_LINK_LIBRARIES(test-nvr ${PROJECT_SOURCE_DIR}/cmake-build-release/libonvif.so pthread)
#    TARGET_LINK_LIBRARIES(test-onvif-check ${PROJECT_SOURCE_DIR}/cmake-build-release/libonvif.so pthread)
#    TARGET_LINK_LIBRARIES(test-abort ${PROJECT_SOURCE_DIR}/cmake-build-release/libonvif.so pthread)
#ELSEIF (OS_NAME STREQUAL "debian12")
##    add_executable(test-onvif-check ${PROJECT_SOURCE_DIR}/test/test-onvif-check.cpp ${SRC_LIST})
##    TARGET_LINK_LIBRARIES(test-onvif-check ${PROJECT_SOURCE_DIR}/build-debian12/libonvif.so)
##    TARGET_LINK_LIBRARIES(test-onvif-check ${LIBS})
#ELSE ()
#ENDIF (OS_NAME STREQUAL "Windows")

