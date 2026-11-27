# znyw-cpp-onvif-controller

ONVIF 协议核心库（C++17 + gSOAP），是 `cpp-onvif-web`（Drogon 服务）和 JNA/Python 调用的共同底层。

## 功能

- ONVIF device / media / PTZ / imaging 四个服务的客户端封装（WSDL：devicemgmt 25.06、media 21.06、ptz 22.12、imaging 19.06）；
- 云台方向/变倍/调焦/光圈连续控制、绝对定位（P/T/Z/F）、Home 位、速度档位（1~8）；
- 设备状态巡检（后台线程周期刷新坐标/空闲/在线状态）、Digest/WSSE 鉴权；
- 厂商适配：大华、大华 NVR、海康、海康 NVR（含通道号解析、媒体服务 v10/v20 回退等兼容逻辑）。

## 产物

| 构建目标 | 产物 | 用途 |
|----------|------|------|
| `onvif_static` | `libonvif.a` / `onvif.lib` | `cpp-onvif-web` 静态链接 |
| `onvif_shared` | `libonvif.so` / `donvif.dll` | JNA（azh-center 本地模式）/ Python ctypes（遗留形态） |

## 目录结构

```
src/                 核心源码
  onvif_controller.*   单设备连接与控制（OnvifController）
  onvif_web.*          多节点管理（WebOnvifController，key=ip:通道号，带锁）
  c_abi.cpp            纯 C ABI 导出（extern "C"，供 JNA/ctypes）
  onvif_struct.h       状态/信息结构体（nlohmann-json 序列化）
3rd/                 gSOAP 生成的协议代码与第三方头文件
ipi-common/          公共库（c_abi_onvif.h、json.hpp、各平台预编译库）
scripts/             遗留 Python FastAPI 封装与测试脚本（预发布未使用）
docs/                文档
cmake/               平台识别与输出目录设置
```

## 构建

```bash
mkdir build-debian12 && cd build-debian12
cmake .. && make -j16        # 产物 libonvif.a
```

支持平台：debian11/debian12/manjaro/Windows（MSVC）。通常由 `znyw-cpp-onvif-web/scripts/compile.sh` 统一完成核心库 + web 的构建。

## 文档

- `docs/云台控制程序分析.md`：**必读**。架构分析、预发布实际部署形态（Drogon 版）、2026-11-27 缺陷修复清单、运行时 register/reload 接口说明与实测记录。
- `docs/readme.md`：gSOAP 框架代码生成流程（typemap 修改、wsdl2h/soapcpp2、WSSE 鉴权引入），需要增删 ONVIF 服务时参考。
