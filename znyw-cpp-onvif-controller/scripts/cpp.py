import ctypes
import json
import platform
import re
from ctypes import c_char_p, c_void_p, c_int, c_bool, c_float
import time
from traceback import format_exc

try:
    from items import *
except:
    from scripts.items import *

""" 获取操作系统设置
    不同的操作系统，读取不同的库文件
"""
def get_os_info():
    OS_ID = platform.system()
    OS_VERSION = ""

    if OS_ID == "Linux":
        with open("/etc/os-release", "r") as f:
            content = f.read()
        os_id = re.findall("^ID=(.*)", content, re.MULTILINE)
        os_version = re.findall("^VERSION_ID=(.+)", content, re.MULTILINE)

        if len(os_id) != 0:
            OS_ID = os_id[0].strip().replace('"', "")

        if len(os_version) != 0:
            OS_VERSION = os_version[0].strip().replace('"', "")

        # print("os_id", OS_ID)
        # print("os_version", OS_VERSION)
    else:
        OS_ID = "Windows"

    OS_NAME = f"{OS_ID}{OS_VERSION}"
    # print("OS_NAME", OS_NAME)
    # print("OS_VERSION", OS_VERSION)

    return OS_NAME



def get_unix_st():
    timestamp_seconds = time.time()
    timestamp_milliseconds = int(timestamp_seconds * 1000)

    return timestamp_milliseconds

class LibCpp(object):
    def __init__(self):
        OS_NAME = get_os_info()

        if OS_NAME == "Windows":
            self.lib = ctypes.CDLL('./libs/donvif.dll')
        else:
            try:
                self.lib = ctypes.CDLL('./libs/libonvif.so')
            except:
                self.lib = ctypes.CDLL('../cmake-build-release/libonvif.so')

        # 函数声明
        # 生成
        self.lib.master_onvif_create.restype = c_void_p
        # destroy
        self.lib.master_onvif_destroy.argtypes = [c_void_p, ]
        self.lib.master_onvif_destroy.restype = None
        
        # node 初始化
        self.lib.init_node.argtypes = [c_void_p, c_char_p, c_char_p, c_char_p, c_int]
        self.lib.init_node.restype = c_bool
        
        # 获取状态
        self.lib.onvif_get_node_state.argtypes = [c_void_p, c_char_p, c_char_p, c_int]
        self.lib.onvif_get_node_state.restype = c_int
        
        # 获取所有node的状态
        self.lib.onvif_get_state_of_all_nodes.argtypes = [c_void_p, c_char_p, c_int]
        self.lib.onvif_get_state_of_all_nodes.restype = c_int
        
        # 获取最后的错误
        self.lib.onvif_get_node_last_error.argtypes = [c_void_p, c_char_p, c_char_p, c_int]
        self.lib.onvif_get_node_last_error.restype = c_int
        
        # 获取设备信息
        self.lib.onvif_get_node_info.argtypes = [c_void_p, c_char_p, c_char_p, c_int]
        self.lib.onvif_get_node_info.restype = c_int
        
        # 获取抓图地址
        self.lib.onvif_get_node_snapshot_uri.argtypes = [c_void_p, c_char_p, c_char_p, c_int]
        self.lib.onvif_get_node_snapshot_uri.restype = c_int
        
        # PTZ控制
        self.lib.onvif_node_controller.argtypes = [c_void_p, c_char_p, c_int, c_float, c_float, c_float, c_float]
        self.lib.onvif_node_controller.restype = c_bool
        
        # P\T 速度设置
        self.lib.onvif_set_node_speed.argtypes = [c_void_p, c_char_p, c_int]
        self.lib.onvif_set_node_speed.restype = c_int
        
        # 初始化
        self.master_handle = self.lib.master_onvif_create()

    def lib_destroy(self):
        self.lib.master_onvif_destroy(self.master_handle)


    def lib_init_node(self, item: InitNodeReq):
        ip_bytes = item.ip.encode('utf-8')
        uname_bytes = item.uname.encode('utf-8')
        passwd_bytes = item.passwd.encode('utf-8')

        ret = self.lib.init_node(self.master_handle, ip_bytes, uname_bytes, passwd_bytes, item.channel_no)

        state = 1 if ret else 0

        return Res(
            ts=get_unix_st(),
            state=state,
            msg="",
            data=None
        )


    def _call_str_with_retry(self, func, *args, buf_size=512):
        """ 调用 C 字符串接口；缓冲区不足时（返回负数）按所需大小自动扩容重试一次 """
        buf = ctypes.create_string_buffer(buf_size)
        out_size = func(*args, buf, buf_size)
        if out_size < 0:
            buf_size = -out_size + 1024
            buf = ctypes.create_string_buffer(buf_size)
            out_size = func(*args, buf, buf_size)
        return out_size, buf


    def lib_onvif_get_node_state(self, item: NodeSearchReq):
        ip_bytes = item.ip.encode('utf-8')

        out_size, buf = self._call_str_with_retry(
            self.lib.onvif_get_node_state, self.master_handle, ip_bytes)

        if out_size < 0:
            return Res(
                ts=get_unix_st(),
                state=0,
                msg=f"buf size 太小 : {out_size}",
                data=None
            )

        res = buf.raw[:out_size].decode('utf-8')
        try:
            res = json.loads(res)
            if pydantic_version == "2":
                node_state = NodeState.model_validate(res)
            else:
                node_state = NodeState.parse_obj(res)
            return Res(
                ts=get_unix_st(),
                state=1,
                msg="",
                data=node_state
            )
        except:
            return Res(
                ts=get_unix_st(),
                state=0,
                msg=res + f" {item.ip}",
                data=None
            )


    def lib_onvif_get_state_of_all_nodes(self, ):
        out_size, buf = self._call_str_with_retry(
            self.lib.onvif_get_state_of_all_nodes, self.master_handle, buf_size=32 * 1024)

        if out_size < 0:
            return Res(
                ts=get_unix_st(),
                state=0,
                msg=f"buf size 太小 : {out_size}",
                data={}
        )

        data = buf.raw[:out_size].decode('utf-8')
        data = json.loads(data)

        return Res(
            ts=get_unix_st(),
            state=1,
            msg="",
            data=data
        )

    def lib_onvif_get_node_last_error(self, item: NodeSearchReq):
        ip_bytes = item.ip.encode('utf-8')

        buf_size = 512
        buf = ctypes.create_string_buffer(buf_size)

        out_size = self.lib.onvif_get_node_last_error(self.master_handle, ip_bytes, buf, buf_size)

        if out_size < 0:
            return Res(
                ts=get_unix_st(),
                state=0,
                msg=f"buf size 太小 : {out_size}",
                data=None
            )

        res = buf.raw[:out_size].decode('utf-8')
        # res = json.loads(res)

        node_error = NodeLastError(error=res)

        return Res(
            ts=get_unix_st(),
            state=1,
            msg="",
            data=node_error
        )


    def lib_onvif_get_node_info(self, item: NodeSearchReq):
        ip_bytes = item.ip.encode('utf-8')

        buf_size = 512
        buf = ctypes.create_string_buffer(buf_size)
        out_size = self.lib.onvif_get_node_info(self.master_handle, ip_bytes, buf, buf_size)

        if out_size < 0:
            return Res(
                ts=get_unix_st(),
                state=0,
                msg=f"buf size 太小 : {out_size}",
                data=None
            )

        res = buf.raw[:out_size].decode('utf-8')

        try:
            res = json.loads(res)
            if pydantic_version == "2":
                node_info = NodeInfo.model_validate(res["device_info"])
            else:
                node_info = NodeInfo.parse_obj(res["device_info"])
            return Res(
                ts=get_unix_st(),
                state=1,
                msg="",
                data=node_info
            )
        except:
            return Res(
                ts=get_unix_st(),
                state=0,
                msg=res + f" {item.ip}",
                data=None
            )


    def lib_onvif_get_node_snapshot_uri(self, item: NodeSearchReq):
        ip_bytes = item.ip.encode('utf-8')

        buf_size = 512
        buf = ctypes.create_string_buffer(buf_size)

        out_size = self.lib.onvif_get_node_snapshot_uri(self.master_handle, ip_bytes, buf, buf_size)

        if out_size < 0:
            return Res(
                ts=get_unix_st(),
                state=0,
                msg=f"buf size 太小 : {out_size}",
                data={}
            )

        res = buf.raw[:out_size].decode('utf-8')
        node_uri = NodeSnapshot(uri=res)

        return Res(
            ts=get_unix_st(),
            state=1,
            msg="",
            data=node_uri
        )


    def lib_onvif_node_controller(self, item: NodeControllerReq):
        ip_bytes = item.ip.encode('utf-8')

        ret = self.lib.onvif_node_controller(self.master_handle, ip_bytes, item.act_id, item.p, item.t, item.z, item.f)

        state = 1 if ret else 0

        return Res(
            ts=get_unix_st(),
            state=state,
            msg="" if ret else f"ptz control failed : {item.ip} act_id={item.act_id}",
            data=None
        )


    def lib_onvif_node_set_speed(self, item: NodeSetSpeedReq):
        ip_bytes = item.ip.encode('utf-8')
        speed = self.lib.onvif_set_node_speed(self.master_handle, ip_bytes, item.opt)

        state = 0 if speed == 0 else 1

        return Res(
            ts=get_unix_st(),
            state=state,
            msg="" if speed else f"ip not register or device not supported : {item.ip}",
            data=speed
        )


