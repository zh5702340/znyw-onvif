#!/bin/bash
set -e  # 遇到错误立即退出

# 颜色输出函数
red() { echo -e "\033[31m$1\033[0m"; }
green() { echo -e "\033[32m$1\033[0m"; }
yellow() { echo -e "\033[33m$1\033[0m"; }

# 日志函数
log_info() { echo "[INFO] $(date '+%Y-%m-%d %H:%M:%S') - $1"; }
log_error() { echo "[ERROR] $(date '+%Y-%m-%d %H:%M:%S') - $1"; }
log_warn() { echo "[WARN] $(date '+%Y-%m-%d %H:%M:%S') - $1"; }

# 显示配置信息
green "=================================================="
green "Compile cpp-onvif-controller && cpp-onvif-web"
green "=================================================="

# 统一目录结构（构建容器内挂载点 /data 对应宿主机上的 znyw-onvif 上级目录）：
#   /data/znyw-onvif/znyw-cpp-onvif-controller   ONVIF 核心库源码
#   /data/znyw-onvif/znyw-cpp-onvif-web          Drogon HTTP 服务源码
#   /data/znyw-onvif/znyw-drogon-1.9.12          Drogon 框架源码（仅重新构建 drogon 时需要）
DIR_CONTROLLER="/data/znyw-onvif/znyw-cpp-onvif-controller/build-debian12"
DIR_WEB="/data/znyw-onvif/znyw-cpp-onvif-web/build-debian12"
DIR_WEB_LIB="/data/znyw-onvif/znyw-cpp-onvif-web/3rd/debian12/lib"
DIR_WEB_INCLUDE="/data/znyw-onvif/znyw-cpp-onvif-web/3rd/debian12/include/onvif"
DIR_CONTROLLER_SRC="/data/znyw-onvif/znyw-cpp-onvif-controller/src"

# 打印 git 分支（非 git 目录时跳过）
web_branch_output=$(git branch 2>/dev/null | grep '^*' | sed 's/^* //' || true)

# 进入 cpp-onvif-controller 目录
if [ ! -d "$DIR_CONTROLLER" ]; then
    log_error ""$DIR_CONTROLLER" directory not found!"
    exit 1
fi
cd "$DIR_CONTROLLER" || exit 1

controller_branch_output=$(git branch 2>/dev/null | grep '^*' | sed 's/^* //' || true)

# 编译 cpp-onvif-controller
yellow "start cpp-onvif-controller"
cmake ..
make -j16
cp libonvif.a $DIR_WEB_LIB
# 同步头文件，保证 web 侧与核心库源码一致
cp $DIR_CONTROLLER_SRC/onvif_controller.h $DIR_CONTROLLER_SRC/onvif_struct.h $DIR_CONTROLLER_SRC/onvif_web.h $DIR_WEB_INCLUDE/

# 进入 cpp-onvif-web 目录
if [ ! -d "$DIR_WEB" ]; then
    log_error ""$DIR_WEB" directory not found!"
    exit 1
fi
cd "$DIR_WEB" || exit 1

yellow "start cpp-onvif-web"

rm -rdf *
cmake ..
make -j16
make install

green "cpp-onvif-controller Current Git branch is: "
red "\t\t$controller_branch_output"
green "cpp-onvif-web Current Git branch is: "
red "\t\t$web_branch_output"
green "Done.."

