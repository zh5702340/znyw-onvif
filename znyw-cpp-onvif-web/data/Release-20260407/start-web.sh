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
green "========================================="
green "Drogon Onvif PTZ Server Starter"
green "========================================="

# 检查工作目录
APP_DIR="/app"
if [ ! -d "$APP_DIR" ]; then
    log_error ""$APP_DIR" directory not found!"
    exit 1
fi

cd "$APP_DIR" || exit 1

./cpp-onvif-web