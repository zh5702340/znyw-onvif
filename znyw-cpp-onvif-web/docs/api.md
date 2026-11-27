# API

## 通用设置

所有接口的请求方式都为 `POST`

请求体中，必须设置 

```json
headers = {
    "Content-Type": "application/json"
}
```



所有的 `Responses`，都遵循以下格式：

```json
{
  "ts": 0,
  "state": 0,
  "msg": "",
  "data": "string"
}
```

- ts

  uint64

  返回时间戳,带毫秒。如：1773728129835

- state

  int

  状态，0:失败或异常；1:成功

- msg

  string

  一般情况下为空字符串，当 state=0 时，msg 内会保存失败原因或者异常代码。

- data

  根据业务的不同，返回不同的数据



## 常见错误

- `sql config is null`

  config.json 中的 sql 没有设置

- `Onvif init device fail: + 错误日志` 

  一般是 config.json 中数据库参数配置错误或者不能连接数据库

- `Onvif device register fail: [ node ] not in DB`

  提交注册的设备码标在数据库中不存在

- `ip not register: ip:port`

   ptz 操作时，设备没有注册



## 设备状态

```json
    dev_state_dict = {
        -4: "账号密码错误",
        -3: "超时",
        -2: "主机离线",
        -1: "设备离线",
        0: "连接中",
        1: "在线",
        2: "通道号不存在"
    }
```




## /center/camera/state

设备状态（实时）

获取设备的准实时状态，大约延时 100 ~ 1000ms

- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   {
    "data": {
      "F": 0.433559,
      "P": -0.548944,
      "T": -0.334727,
      "Z": 0.746875,
      "is_idle": true,						// 设备是否在运动中
      "is_ptz": false,						// 设备是否有 PTZ 功能
      "relogin_times": 0,				 // 重连次数
      "state": 1									
    },
    "msg": "",
    "st": 1773730398538,
    "state": 1
  }
  ```





## /center/camera/state_of_all_nodes 

所有设备状态（非实时，速度快）

每个注册的设备，会在后台每隔 60 秒，更新一次实时状态。本接口获取到的数据，确定是在 60 秒内的数据。

- Request

  不需要
  
- Responses

  ```json
  {
      "data": {
          "192.168.1.108:1": {
              "F": 0,
              "P": 0.8885,
              "T": 0.243273,
              "Z": 0.05,
              "is_idle": true,
              "is_ptz": false,
              "relogin_times": 0,
              "state": 1
          },
          "192.168.1.112:6": {
              "F": 0,
              "P": 0.642778,
              "T": 0.81,
              "Z": 1,
              "is_idle": true,
              "is_ptz": false,
              "relogin_times": 0,
              "state": 1
          },
          "192.168.1.113:1": {
              "F": 0,
              "P": -0.660333,
              "T": 0.805778,
              "Z": 0,
              "is_idle": true,
              "is_ptz": false,
              "relogin_times": 0,
              "state": 1
          }
      },
      "msg": "",
      "st": 1775527153159,
      "state": 1
  }
  ```



## /center/camera/node_info

设备信息

如固件号 生产商等等

- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   {
    "data": {
      "FirmwareVersion": "3.200.0000008.0.R, Build Date 2024-03-12",   		// 固件版本
      "HardwareId": "1.00",				// 硬件Id
      "Manufacturer": "Dahua",		// 制造商
      "Model": "DH-SD-60D4BCDU-XY",		// 型号
      "SerialNumber": "BD10EC4PAN3DED2"	// 序列号
    },
    "msg": "",
    "st": 1773730528828,
    "state": 1
  }
  
  ```
  



## /center/camera/snapshoturi 

抓图地址

- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   {
  "data": {
    "uri": "http://192.168.0.108/onvif/snapshot?channel=1&subtype=0"
  },
  "msg": "",
  "st": 1773730592759,
  "state": 1
  }
  ```
  



## /center/camera/goto
- Request

  ```json
  data = {
          "node": "192.168.1.108:1",
          "p": 0.12,
          "t": 0.12,
          "z": 0.12,
          "f": 0.0,
      }
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```

## /center/camera/zero
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/left
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/right 
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/up
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/down
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/zoom_up
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/zoom_down
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/ptz_stop
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/focus_up
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/focus_down
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/focus_stop
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/iris_up
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
## /center/camera/iris_down
- Request

  ```json
  data = {"node": "192.168.1.108:1"}
  ```

- Responses

  ```json
   { "data": "",  "msg": "",  "st": 1773730592759,"state": }
  ```
  
  
## /center/camera/speed_info
- Request

  ```json
  data = { "node": "192.168.1.108:1", "opt": 0}
  ```

  opt:

  - 0

    获取当前speed值

  - 1~8

    设置 speed 为 opt 值

  - 101

    speed -

  - 102

    speed +

  

- Responses

  ```json
   {
      "data": 4,  // 返回操作后的速度，在 1 ~ 8 之间
      "msg": "",  
       "st": 1773730592759,
       "state": 
   }
  ```













