# 一. 说明

## 1.1 介绍

gSOAP 负责生成 c++ 的 onvif 的代码框架和运行库，一般是静态库。

onvif 提供各种 wsdl 文件，根据需要自由选择。

gSOAP 将通过 wsdl2h 将需要的 wsdl 文件转换为一个头文件

又通过 soapcpp2 将头文件转换为项目最终需要引入的头文件和源文件。

一般来说，gSOAP是前向兼容的。新版会兼容老版。



## 1.2 需求与坑

要增加 wsse plugin（账号登录鉴权） 的支持。

在此需求下有以下几个坑，具体解决方法 可以参考 [this](https://www.bilibili.com/video/BV1V142187pN) 和 [this](https://www.cnblogs.com/lidabo/p/6553279.html)。[this](https://www.genivia.com/doc/wsse/html/wsse.html)是官方的说明。

- 需要修改 typemap 
- 需要在生成的头文件中 新增 `#import "wsse.h"`
- 需要将相关的源码也一并引入
- 相关的源码有些是 c 文件，需要rename为cpp文件



## 1.3 版本

- gsoap

  `https://sourceforge.net/projects/gsoap2/files/gsoap_2.8.139.zip/download`

- onvif（wsdl）

  `https://github.com/onvif/specs/releases/tag/25.06`

  但实际上采用线上获取的方式，具体 wsdl 版本

  - media: 	21.06
  - ptz: 22.12
  - devicemgmt: 25.06
  - imaging： 19.06





# 二. gSOAP 生成

项目目录结构

```shell
qxx@qxx-manjaro /d/w/c/test-onvif> tree . -d
.
├── 3rd																			# 项目第三方目录
│   ├── include															# 编译生成的 gsoap 头文件
│   ├── include_win												 # win 下编译需要 openssl 头文件
│   │   ├── openssl												   
│   ├── libs			
│   │   ├── linux-manjaro									# gsoap 的库文件
│   │   └── win
│   └── src
└── data		
   └── gsoap-2.8-win											# gsoap 在 windows 下的编译项目
   └── wsdl-linux													# gsoap 框架生成的工作目录
  		├── typemap.dat											 # gsoap 源码目录copy而来
        ├── custom														# gsoap 源码对应目录
        ├── import
        ├── plugin
        ├── plugin-source-cpp								# 整理后的 plugin 源码（c改为cpp）
        └── out																# 最后的生成目录，其内容将copy到3rd对应目录
```





## 2.1 编译

比较简单，可与项目目录分开。实际上这一步在 linux 下可以省略，因为后续通过 wsdl2h 和 soapcpp2 ，生成新的头文件和源码，直接和自己的项目结合。

在win下，因为原生 wsdl2h 不带 https 连接的功能，所以可以在win下自行编译wsdl2h以支持https，see [this](https://blog.csdn.net/noevil/article/details/136453799)，同时也要编译 gsoap 的静态库。

windows 的 gsoap 编译，可以参看 `/data/gsoap-win`，该目录为 windows 下的gsoap编译项目。

```shell
# 解压缩后进入目录
mkdir build
cd build
../configure --prefix=$(pwd)/install --with-openssl
make -j16
make install
```

之后将在 build/install 下生成编译的结果

```shell
qxx@qxx-manjaro /d/s/a/g/b/install> tree . -d
.
├── bin														# wsdl2h 和 soapcpp2，只有在开发时需要，部署时不需要
├── include												# stdsoap2.h
├── lib														# 库文件
│   └── pkgconfig
└── share												# wsdl2h 和 soapcpp2 时需要引用
    └── gsoap
        ├── custom
        ├── extras
        ├── import
        ├── plugin
        └── WS
```



## 2.2 生成框架代码



### 2.2.1 typemap 设置

typemap 在`gsoap`目录下，可以拷贝到项目文件夹。

typemap 主要是设置各种 xml 和 c 的头文件之间的关联。至少需要改2个项目。

在后期编译项目期间，如果发生诸如 xsd__dataTime 找不到的情况，都可以在 typemap 中来找对应的条目，然后看其是调用的哪一个源文件。

 

- xsd__duration

  取消掉注释

  ```shell
  #       Uncomment the line below to use LONG64 int for xsd:duration instead of
  #       mapping xsd:duration to string (in milliseconds precision).
  #       Then rerun wsdl2h and also compile and link custom/duration.c.
  #
  xsd__duration = #import "custom/duration.h" | xsd__duration
  ```

- xsd__dateTime

  ```shell
  #       Uncomment the line below to use timeval with usec precision xsd:dateTime
  #       Then rerun wsdl2h and also compile and link custom/struct_timeval.c.
  xsd__dateTime = #import "custom/struct_timeval.h" | xsd__dateTime
  ```



### 2.2.2 wsdl2h 生成 onvif.h

采用在线wsdl文件的模式，而不是自己先下载到本地。

好处是，在处理过程中，会自动下载 wsdl 对应的 xsd 文件，而不需要自己去一个个找。



当然也可以使用离线的方式处理，需要：

1. 手动将 wsdl 和 xsd 文件放到本地，同时根据 wsdl 和 xsd 里的 import 的 xsd 提前下载好；
2. 将 wsdl 和 xsd 里相关的 import 的 xsd 地址，修改为当前目录。
3. wsdl-win 目录下，即为全部下载好的情况。



当前需要如下几个 wsdl，分别是：`devicemgmt、media、PTZ、imaging`。



```shell
# 进入 typemap.dat 目录
wsdl2h \
	-x -c++11 -t ./typemap.dat \
	https://www.onvif.org/ver10/device/wsdl/devicemgmt.wsdl \
	https://www.onvif.org/ver10/media/wsdl/media.wsdl \
	https://www.onvif.org/ver20/ptz/wsdl/ptz.wsdl \
	https://www.onvif.org/ver20/imaging/wsdl/imaging.wsdl \
	-o onvif.h
	
# 纯c
wsdl2h \
	-x -c -s -t ./typemap.dat \
	https://www.onvif.org/ver10/device/wsdl/devicemgmt.wsdl \
	https://www.onvif.org/ver20/media/wsdl/media.wsdl \
	https://www.onvif.org/ver20/ptz/wsdl/ptz.wsdl \
	https://www.onvif.org/ver20/imaging/wsdl/imaging.wsdl \
	-o onvif.h
	
# 离线
wsdl2h -x -c++17 -t ./typemap.dat -o onvif.h ./devicemgmt.wsdl ./media.wsdl ./ptz.wsdl ./imaging.wsdl
```



### 2.2.3 在 onvif.h 中，添加 wsse 头文件

增加了鉴权的功能

```shell
vim onvif.h

#import "wsse.h"
#import "xop.h"	// xop = <http://www.w3.org/2004/08/xop/include>
#import "wsa5.h"	// wsa5 = <http://www.w3.org/2005/08/addressing>
```



### 2.2.4 soapcpp2 生成 gsoap 框架代码

实际上，这里生成的框架代码，是 linux 和 windows 通用的。

```shell
# -x 表示不生成 xml 文件，实际中可以生成，接口的定义都在里面
soapcpp2  -j  -L -C -x -I import:custom:plugin -d out onvif.h

# win 下
.\soapcpp2.exe  -j  -L -C -x -Iimport -Icustom -Iplugin -d out onvif.h
```





### 2.2.5 其他相关的源码文件

- 在源码目录`./gsoap-2.8/gsoap`

  ```shell
  # 项目是基于c++的，所以拷贝cpp文件，如果是纯c，则拷贝c文件
  stdsoap2.h
  stdsoap2.cpp
  dom.cpp
  ```
  
- 在源码目录 `./gsoap-2.8/gsoap/custom`

  ```shell
  # 即在 typemap 中指定的文件
  duration.h
  duration.c
  struct_timeval.h
  struct_timeval.c
  ```
  
- 在源码目录 `./gsoap-2.8/gsoap/plugin`

  ```shell
  # 主要是多线程和鉴权，如果是纯c，拷贝c文件
  threads.h
  threads.c
  wsaapi.h
  wsaapi.c
  smdevp.h
  smdevp.c
  mecevp.h
  mecevp.c
  wsseapi.h
  wsseapi.cpp
  ```
  

以上文件都已经 copy 到 plugin-source-cpp 目录，并已经更名为 cpp 文件





## 2.3 引入项目

将生成的 `*.h`和`*.cpp、*.c`文件拷贝到自己的项目，注意，`onvif.h`可以不用引入（它由wsdl2h生成，作用是为了下一步的soapcpp2）。

将任意一个`*.nsmap`文件改名（所有的nsmap文件内容都是一样的），比如改为`ns.nsmap.cpp`，也拷贝到自己的项目。没有它，会有 `namespaces`未定义的奇葩错误。



下面是在本机上的目录操作，将框架代码引入项目。

```shell
# linux
cd ../../3rd && rm -rdf ./include/* && rm ./src/* && 
cd ../data/wsdl-linux/out && cp PTZBinding.nsmap PTZBinding.nsmap.cpp && 
cp ../plugin-source-cpp/* ./ && 
cp *.h ../../../3rd/include/ && cp *.cpp ../../../3rd/src/
cd ../3rd && cp -r include/* ../../../3rd/include/ &&
cd ../3rd && cp -r src/* ../../../3rd/src/ 
```



## 2.4 Cmake 设置

```cmake
# 必须的几个库
set(LIBS gsoap++ gsoapck++ gsoapssl++ ssl crypto)

# 可执行文件
# 3RD_SRC_LIST 就是 gsoap 的源码，和其他的第三方依赖比如 opencv
# SRC_LIST 为我们自己的源码
# 必须 WITH_OPENSSL WITH_DOM
add_executable(test-onvif ${PROJECT_SOURCE_DIR}/main.cpp  ${3RD_SRC_LIST} ${SRC_LIST})
target_compile_definitions(test-onvif PRIVATE WITH_OPENSSL WITH_DOM)
TARGET_LINK_LIBRARIES(test-onvif ${LIBS})
```





# 三. onvif 开发

