# 一. 说明

通过 onvif 控制大华、海康等球机。采用 gsoap c++17 编译，提供 c abi 接口，以支持其他语言如 c#、java 等来调用。

 release 中的 Main.java 为一个通过 jna 调用的例子。

```shell
qxx@qxx-manjaro /d/w/c/c/d/R/V0.1 (V0.1)> tree .
.
├── jnaTestOnvif.jar			# java -jar jnaTestOnvif.jar
├── Main.java						 # 源码
└── readme.md
```

jnaTestOnvif.jar 包中已经包含了 windows 下的库文件。

linux 的库文件需要根据平台版本等情况对应编译。



目前为第一版，后续有新的需求可持续更新。

在 NVR 到位后，会后续跟进 NVR 的 onvif 控制。





# 二. 开放接口

开放接口如下：

```c++
    OnvifHandle * onvif_create(const char * ip, const char * uname, const char * passwd);
    void onvif_destroy(OnvifHandle * onvif_handle);
    int onvif_get_info(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
    int onvif_get_state(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
    int onvif_get_last_error(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
    int onvif_get_snapshot_uri(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
    bool onvif_controller(OnvifHandle * onvif_handle, int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);
```



## 2.1 创建 onvif 对象

```c++
OnvifHandle * onvif_create(const char * ip, const char * uname, const char * passwd);
```

返回一个对象指针，用于后续操作。



## 2.2 清理 onvif 对象

```c++
    void onvif_destroy(OnvifHandle * onvif_handle);
```





## 2.3 获取系统信息

```c++
    int onvif_get_info(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
```

以 java 为例：

```java
// 新建一个 byte 数组，并定义长度
int buf_size = 1024;		
byte[] out_buf = new byte[buf_size];
// 请求后返回实际的字节长度 out_size
int out_size = CLibraryOnvif.INSTANCE.onvif_get_info(onvif_handle, out_buf, buf_size);
if (out_size < 0) {
    // 如果小于 0 ，比如 out_size = -2048,说明 buf 长度不够，真实的长度为 2048
    // 根据长度重新初始化 byte 数组
    buf_size = abs(out_size);
    out_buf = new byte[buf_size];
    out_size = CLibraryOnvif.INSTANCE.onvif_get_info(onvif_handle, out_buf, buf_size);
}
// 根据实际的字节长度，将 byte 数组转为 java 的字符串
String infoString = new String(out_buf, 0, out_size);
```

返回的字符串为 json 字符串（需自己load为对应语言的json格式），当前结构如下：

```json
{
    "device_info": {
        "FirmwareVersion": "3.200.0000008.0.R, Build Date 2024-03-12",		
        "HardwareId": "1.00",																							 
        "Manufacturer": "Dahua",
        "Model": "DH-SD-60D4BCDU-XY",
        "SerialNumber": "BD10EC4PAN3DED2"
    },
    "last_error": "",
    "stream_info": {
        "height": 1080,
        "rtsp_uri": "rtsp://admin:test@123456@192.168.0.108:554/cam/realmonitor?channel=1&subtype=0&unicast=true&proto=Onvif",
        "snapshot_uri": "http://192.168.0.108/onvif/snapshot?channel=1&subtype=0",
        "width": 1920
    }
```

device_info 是硬件信息；

last_error 是错误信息，如果 onvif_create 正常的话，应该是空字符串；

stream_info 是媒体信息，一般而言，一个球机会提供多路视频流，当前我们只返回一个视频流，基于以下条件：

1. 选择视频分辨率为 1920x1080 的
2. 如果没有，选择主视频流

信息内容为：

- rtsp_uri

  rtsp 地址

- snapshot_uri

  抓图地址

- width && height

  分辨率



该接口的返回内容，后续可根据需要修改。



## 2.4 获取 PTZF 状态

```c++
    int onvif_get_state(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
```

请求参数和处理方式同 onvif_get_info。

PTZF 分别代表了球机的几种运动：左右、上下、缩放、聚焦。



- is_idle

  球机当前的运动状态，true 表示当前球机运动都已完成，当前可以执行下一步动作；false 表示上一个运动仍在持续，需要等待动作完成。
  
  

返回的 json 字符串：

```json
{
    "P": -0.6196666955947876,
    "T": 0.601272702217102,
    "Z": 0.03125,
    "F": 0.5,
    "is_idle": true
}
```



经过测试，onvif_get_state 最快也要 300 ms 才能返回结果，可能会导致真实状态的滞后性。所以，在实操中建议多获取几次，比如连续 3 次都为需要的状态时，才最终确定。



## 2.5 获取最后一条错误

```c++
    int onvif_get_last_error(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
```

参数处理同 onvif_get_info，但最终返回的是普通的字符串，无需 json load。



## 2.6 获取抓图地址

```c++
    int onvif_get_snapshot_uri(OnvifHandle * onvif_handle, char *out_buf, const int buf_size);
```

参数处理同 onvif_get_info，但最终返回的是普通的字符串，无需 json load。

一般而言，抓图地址除非是更新了固件或者视频流的设置，它会是固定不变的。在 onvif_get_info 中就有它。





## 2.7 球机控制

下一章节单独说明



# 三. 球机控制

```c++
   bool onvif_controller(OnvifHandle * onvif_handle, int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);
```

## 3.1 act_id

运动指令 id，主要分为 3 类

- 持续运动
- 停止持续运动
- 绝对运动



### 3.1.1 持续运动

- 0     Zoom-
- 1    上
- 2    Zoom+
- 3    左
- 5    右
- 6    Focus-
- 7    下
- 8    Focus+

这类运动一般都是指，在当前状态和位置，持续做某动作，直至超时或主动停止。

比如界面上，按下 “左” 按钮，则发送指令，球机将持续向左移动；当鼠标按键抬起，将发送一个停止指令；对应着鼠标左键的“按下->抬起”动作。

持续运动不需要 ptzf 的参数，c 原型中已经设置了默认值。但其他的语言调用时可能需要显式地传递参数，全部为 0.0 即可。



### 3.1.2 停止持续运动

- 12

  停止除 Focus 以外的持续运动

- 13    

  停止 Focus 运动

如上，一般会在鼠标抬起后发送该指令。ptzf 参数规则如上。



### 3.1.3 绝对运动

绝对运动有 4 个参数

- P

  左右运动，取值范围 [-1, 1]


- T

  上下运动，取值范围 [-1, 1]

- Z

  缩放，取值范围 [0, 1]

- F

  聚焦，取值范围 [0, 1]

一般会用到前 3 个，大部分球机都会有自动聚焦的功能。

在某些场景下，可能自动对焦会失效，才需要 F 参数。

- 4    

  goto 原点，即 ptzf 全部为 0.0

- 9

  goto 到指定 ptz，不关心 F 参数

- 10

  goto 到指定的 ptzf



## 3.2 状态判断

假设我现在的需求是：

1. 发送指令：移动到指定 PTZ
2. 抓图

那么，在我给出 goto ptz 指令后，这个过程不是一瞬间完成的，而是需要一定的时间。所以需要确定球机的状态——是否已经移动完成并且静止了。

所以上面的步骤应该是：

1. 发送指令：移动到指定 PTZ
2. 每隔一小段时间，查询状态，确定球机到位并且静止
3. 抓图





