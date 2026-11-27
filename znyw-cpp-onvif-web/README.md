# znyw-cpp-onvif-web

摄像机 ONVIF 云台控制的 HTTP 接入服务（Drogon 框架），产物为单文件可执行程序 `cpp-onvif-web`，对外提供 `/center/camera/*` 接口，供 azh-center `RemotePtzClient` 调用。

## 功能

- PTZ 控制：方向/停止、变倍、调焦、光圈、绝对定位（goto）、回零、速度档位（`/center/camera/speed_info`，opt=0 查询、101 降档、102 升档、1~8 设档）；
- 状态与信息：单节点实时状态（`/state`）、全部节点状态（`/state_of_all_nodes`）、设备信息（`/node_info`）、抓图地址（`/snapshoturi`）、健康检查（GET `/check_alive`）；
- 设备注册：
  - 启动时按 `config.json` 中 `plugin_dev_init.sql_for_all_dev` 从业务库读出全部摄像机自动注册（重启自动恢复）；
  - `POST /center/camera/register`：运行时直接注册（body `ip/uname/passwd/channel_no`，内存注册）；
  - `POST /center/camera/reload`：运行时从 DB 重载（body `{}` 全量，或 `{"device_code_path":"..."}` 单台），新增设备无需重启容器；
- 节点 key 统一为 `ip:通道号`，请求字段为 `node`。

## 目录结构

```
main.cc              入口（加载 config.json，创建 PTZ 任务队列）
controllers/         HTTP 路由与参数处理（Controller）
plugins/             plugin_onvif（WebOnvifController 实例）、plugin_dev_init（DB 自动注册/重载）
items/               ApiResponse 等公共结构
3rd/debian12/        预编译依赖：libdrogon/libtrantor/libonvif 及头文件
scripts/compile.sh   一键构建（核心库 + 本服务）
config.json          运行配置：监听端口、db_clients、plugin_dev_init SQL
docs/                api.md（接口文档）、部署说明.md（镜像制作/配置/部署）
```

## 构建与部署

构建见仓库根 `README.md`（`scripts/compile.sh`，产物 `build-debian12/install/Release/cpp-onvif-web`）。

部署目录（容器 `/app` 挂载）只需 4 项：`cpp-onvif-web`、`config.json`、`start-web.sh`、`static/`。

`config.json` 要点：

- `listeners`：默认 `0.0.0.0:9997`；
- `db_clients`：业务库连接（OceanBase，mysql 协议），账号建议只读；
- `plugin_dev_init.sql_for_all_dev`：查询全部需注册的摄像机（字段：ip/uname/passwd/channel_no），**换线路部署时必须确认指向本线路库**，否则设备不会注册（报 `ip not register`）。

## 文档

- `docs/api.md`：接口详细说明；
- `docs/部署说明.md`：基础镜像制作、config.json 配置详解、部署步骤；
- `../znyw-cpp-onvif-controller/docs/云台控制程序分析.md`：整体架构与修复记录。
