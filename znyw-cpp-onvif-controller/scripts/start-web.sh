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

# 设置默认环境变量
WORKERS=${WORKERS:-1}
TIMEOUT=${TIMEOUT:-120}
MAX_REQUESTS=${MAX_REQUESTS:-0}
LOG_LEVEL=${LOG_LEVEL:-info}
PORT=${PORT:-8000}
HOST=${HOST:-0.0.0.0}
KEEP_ALIVE=${KEEP_ALIVE:-90}


# 显示配置信息
green "========================================="
green "FastAPI Application Starter"
green "========================================="
log_info "Workers: $WORKERS"
log_info "Timeout: $TIMEOUT"
log_info "Max requests: $MAX_REQUESTS"
log_info "KEEP_ALIVE: $KEEP_ALIVE"
log_info "Log level: $LOG_LEVEL"
log_info "Host: $HOST"
log_info "Port: $PORT"
log_info "Current directory: $(pwd)"
log_info "Python version: $(python3 --version)"

# 检查工作目录
APP_DIR="/data"
if [ ! -d "$APP_DIR" ]; then
    log_error ""$APP_DIR" directory not found!"
    exit 1
fi

log_info "Changing to application directory: $APP_DIR"
cd "$APP_DIR" || exit 1

# 启动应用
green "========================================="
green "Starting Gunicorn server..."
green "========================================="

exec gunicorn  \
  -k uvicorn.workers.UvicornWorker \
  -w ${WORKERS} \
  --bind ${HOST}:${PORT} \
  --timeout ${TIMEOUT} \
  --max-requests ${MAX_REQUESTS} \
  --log-level ${LOG_LEVEL} \
  --access-logfile - \
  --error-logfile - \
  --keep-alive ${KEEP_ALIVE} \
  web:app 
