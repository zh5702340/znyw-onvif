# 一. 更新记录

| 更新日期   | Release 版本                        | 说明                            |
| ---------- | ----------------------------------- | ------------ |
| 2026-04-02 | Release-20260402 |1. onvif 鉴权全部修改为 digest 方式              |
|  |    | 2. 解决海康设备点击光圈出错的问题 (设备本身就不支持光圈调节)            |
|            |         | 3. 新增获取 speed 速度的接口             |

**遗留问题**

当前海康设备无法获取 focus 的状态取值。




# 二. 发布说明
根据 debian12 编译发布。
- debian12-onvif-cpp.v0.1.tar

  为 docker 基础镜像

- Release-*.zip

  发布的二进制文件，部署方式见内部的文档





# 三. 设备设置 onvif 方式

目前测试了以下几类设备，全部采用 Digest 认证方式。设备web上的设置方法如下



## 3.1 大华高清球机
![](./imgs/dh-onvif-sd-check.jpg)
![](./imgs/dh-onvif-sd-srv.jpg)
![](./imgs/dh-onvif-sd-account.jpg)


## 3.2 大华双目热成像球机
![](./imgs/dh-onvif-tpcsd-check.jpg)
![](./imgs/dh-onvif-tpcsd-account.jpg)



## 3.3 海康高清球机
![](./imgs/hk-onvif-sd-check.jpg)