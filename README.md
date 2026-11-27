# znyw-onvif

供电智能运维平台 —— 摄像机 ONVIF 云台控制接入服务统一仓库。

平台通过本服务控制现场摄像机云台（方向/变倍/调焦/光圈/绝对定位/速度档位）、读取设备状态与信息、获取抓图地址。azh-center 的 `RemotePtzClient` 通过 HTTP 调用本服务，本服务再以 ONVIF 协议（SOAP over HTTP）对接海康、大华摄像机及 NVR。

## 仓库结构

| 目录 | 说明 |
|------|------|
| `znyw-cpp-onvif-controller/` | ONVIF 协议核心库（C++17 + gSOAP），产出 `libonvif.a`，封装设备连接、PTZ/成像控制、状态巡检、Digest/WSSE 鉴权 |
| `znyw-cpp-onvif-web/` | Drogon HTTP 服务（`cpp-onvif-web`），对外提供 `/center/camera/*` 接口，启动时从数据库自动注册摄像机 |
| `znyw-drogon-1.9.12/` | Drogon 框架源码（仅需要重新构建 Drogon 库本身时使用；日常构建用 `znyw-cpp-onvif-web/3rd/` 下的预编译库） |

## 调用链

```
znyw-admin-web（云台面板/实时视频）
   → azh-center（Java，RemotePtzClient）
   → cpp-onvif-web（本仓库，HTTP 9997，/center/camera/*）
   → 摄像机 / NVR（ONVIF 协议，Digest/WSSE 鉴权）
```

## 构建

在 192.168.1.200 上（构建镜像 `debian12-onvif-cpp-builder:v0.1`，由运行镜像 `debian12-onvif-cpp:v0.1` 加 `build-essential cmake` 制作）：

```bash
docker run --rm -v <znyw-onvif上级目录>:/data -w /data debian12-onvif-cpp-builder:v0.1 \
  bash -c 'mkdir -p /data/znyw-onvif/znyw-cpp-onvif-controller/build-debian12 /data/znyw-onvif/znyw-cpp-onvif-web/build-debian12 \
    && bash /data/znyw-onvif/znyw-cpp-onvif-web/scripts/compile.sh'
```

`compile.sh` 先编核心库 `libonvif.a` 并拷入 web 侧 `3rd/debian12/lib`，再编 web 服务；产物在 `znyw-cpp-onvif-web/build-debian12/install/Release/`。

## 部署（预发布 192.168.1.200）

- 容器：`azh-onvif-web`（镜像 `debian12-onvif-cpp:v0.1`，host 网络，端口 9997）。
- 目录：`/data/docker-java-vue/azh-onvif-web/app/`（挂载容器 `/app`），部署只需替换 `cpp-onvif-web` 并 `docker restart azh-onvif-web`。
- 配置：`config.json`——数据库连接（`db_clients`）、摄像机注册 SQL（`plugin_dev_init`）、监听端口。
- 注册机制：启动时按 `sql_for_all_dev` 从业务库读出全部摄像机自动注册；运行中新增设备调 `POST /center/camera/reload` 即可，无需重启。

## 文档索引

| 文档 | 内容 |
|------|------|
| `znyw-cpp-onvif-controller/docs/云台控制程序分析.md` | 架构分析、预发布部署形态、缺陷修复记录、register/reload 接口说明与实测记录 |
| `znyw-cpp-onvif-controller/docs/readme.md` | gSOAP/ONVIF 框架代码生成流程（wsdl2h/soapcpp2、typemap、WSSE） |
| `znyw-cpp-onvif-web/docs/api.md` / `api.html` | HTTP 接口文档 |
| `znyw-cpp-onvif-web/docs/部署说明.md` | 基础镜像制作、config.json 配置、部署目录说明 |
