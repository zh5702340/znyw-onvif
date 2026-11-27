cmake_minimum_required(VERSION 3.15) # 3.15+ 对 CMAKE_MSVC_RUNTIME_LIBRARY 支持更好
project(gSOAP)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# === 关键：设置 MSVC 运行时库 ===
# 确保这与你的 OpenSSL 静态库的编译方式匹配
# /MT (静态链接运行时)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
# 如果是 Debug 配置且想用 /MTd:
# set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDebug")
# 如果想用 /MD (动态链接运行时):
# set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
# 如果是 Debug 配置且想用 /MDd:
# set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDebugDLL")


# 基础配置
set(GSOAP_ROOT_DIR ${PROJECT_SOURCE_DIR}) # 明确定义根目录
INCLUDE_DIRECTORIES(${GSOAP_ROOT_DIR}/include)
set(SOAP_SOURCES ${GSOAP_ROOT_DIR}/src/stdsoap2.cpp ${GSOAP_ROOT_DIR}/src/dom.cpp) # 使用绝对路径更清晰
set(GSOAP_DEFINITIONS
        -DWIN32
        -D_WINDOWS
        -DWITH_NONAMESPACES
        -DWITH_COOKIES
        #-DWITH_GZIP # 如果需要 GZIP
        -DWITH_OPENSSL # 即使基础库不带，ssl库肯定需要
        -DWITH_TLS
)

# Windows 系统库
set(GSOAP_WIN_LIBS ws2_32 crypt32 advapi32 user32 gdi32) # 提前定义好

# --- OpenSSL 配置 ---
set(OPENSSL_ROOT_DIR "${GSOAP_ROOT_DIR}/ssl") # 确保这个路径正确

set(OPENSSL_INCLUDE_DIR "${OPENSSL_ROOT_DIR}/include")
# 确保 libs 目录下有正确的 libssl.lib 和 libcrypto.lib (静态库，且与运行时库匹配)
set(OPENSSL_LIBRARY_DIR "${OPENSSL_ROOT_DIR}/libs")

message(STATUS "OPENSSL_INCLUDE_DIR " ${OPENSSL_INCLUDE_DIR})
INCLUDE_DIRECTORIES(${OPENSSL_INCLUDE_DIR})
message(STATUS "OPENSSL_LIBRARY_DIR " ${OPENSSL_LIBRARY_DIR})

# --- 检查 OpenSSL 路径是否存在 ---
if(NOT EXISTS ${OPENSSL_INCLUDE_DIR})
    message(FATAL_ERROR "OpenSSL include directory not found: ${OPENSSL_INCLUDE_DIR}")
endif()
if(NOT EXISTS ${OPENSSL_LIBRARY_DIR})
    message(FATAL_ERROR "OpenSSL library directory not found: ${OPENSSL_LIBRARY_DIR}")
endif()

# --- 查找 OpenSSL 库文件 ---
find_library(OPENSSL_SSL_LIBRARY
        NAMES ssl libssl # 尝试不同名字
        PATHS ${OPENSSL_LIBRARY_DIR}
        NO_DEFAULT_PATH
)
find_library(OPENSSL_CRYPTO_LIBRARY
        NAMES crypto libcrypto # 尝试不同名字
        PATHS ${OPENSSL_LIBRARY_DIR}
        NO_DEFAULT_PATH
)

if(OPENSSL_SSL_LIBRARY AND OPENSSL_CRYPTO_LIBRARY)
    set(OPENSSL_FOUND TRUE)
    message(STATUS "Found OpenSSL SSL Library: ${OPENSSL_SSL_LIBRARY}")
    message(STATUS "Found OpenSSL Crypto Library: ${OPENSSL_CRYPTO_LIBRARY}")
else()
    set(OPENSSL_FOUND FALSE)
    message(WARNING "OpenSSL libraries (libssl.lib, libcrypto.lib) not found in ${OPENSSL_LIBRARY_DIR}. Building without OpenSSL support.")
endif()


# 1. libgsoap++ (基础库)
add_library(gsoap++ STATIC ${SOAP_SOURCES})
target_compile_definitions(gsoap++ PRIVATE ${GSOAP_DEFINITIONS})
# 移除 -DWITH_OPENSSL -DWITH_TLS 从基础库定义，除非你真的在基础库里用了
target_include_directories(gsoap++ PUBLIC ${GSOAP_ROOT_DIR}/include ${GSOAP_ROOT_DIR}/src) # 使用根目录变量
target_link_libraries(gsoap++ ${GSOAP_WIN_LIBS}) # 使用预定义的系统库列表

# 2. libgsoapck++ (带Cookie)
# 注意：这里的定义其实和 gsoap++ 一样了，因为 GSOAP_DEFINITIONS 里包含了 COOKIES
# 如果你只想让这个库有 COOKIES，需要调整 GSOAP_DEFINITIONS 的使用
add_library(gsoapck++ STATIC ${SOAP_SOURCES})
target_compile_definitions(gsoapck++ PRIVATE ${GSOAP_DEFINITIONS}) # 如果只要 COOKIES，需要定制
target_include_directories(gsoapck++ PUBLIC ${GSOAP_ROOT_DIR}/include ${GSOAP_ROOT_DIR}/src)
target_link_libraries(gsoapck++ ${GSOAP_WIN_LIBS})

# 3. libgsoapssl++ (带SSL)
if(OPENSSL_FOUND)
    # 为 SSL 库添加 SSL 相关定义
    list(APPEND GSOAP_SSL_DEFINITIONS ${GSOAP_DEFINITIONS} -DWITH_OPENSSL -DWITH_TLS) # 确保包含 SSL 定义

    add_library(gsoapssl++ STATIC ${SOAP_SOURCES})
    target_compile_definitions(gsoapssl++ PRIVATE ${GSOAP_SSL_DEFINITIONS})
    target_include_directories(gsoapssl++ PUBLIC
            ${GSOAP_ROOT_DIR}/include
            ${GSOAP_ROOT_DIR}/src
            ${OPENSSL_INCLUDE_DIR}
    )
    # === 关键：正确链接 OpenSSL 库和系统库 ===
    target_link_libraries(gsoapssl++
            ${GSOAP_WIN_LIBS}           # Windows 系统库
            ${OPENSSL_SSL_LIBRARY}      # OpenSSL SSL 静态库
            ${OPENSSL_CRYPTO_LIBRARY}   # OpenSSL Crypto 静态库
            # 如果 OpenSSL 静态库本身还依赖其他库，可能也需要加在这里
    )
    message(STATUS "Target 'gsoapssl++' will be built with OpenSSL support.")
else()
    message(STATUS "Target 'gsoapssl++' will NOT be built because OpenSSL was not found.")
endif()

# --- 安装规则 (可选) ---
#install(TARGETS gsoap++ gsoapck++ gsoapssl++
#    ARCHIVE DESTINATION lib
#    LIBRARY DESTINATION lib
#)
#install(FILES ${GSOAP_ROOT_DIR}/src/stdsoap2.h DESTINATION include) # 注意路径
