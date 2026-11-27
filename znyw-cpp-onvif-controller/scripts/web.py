# from uvicorn.config import LOGGING_CONFIG
# LOGGING_CONFIG["formatters"]["default"]["fmt"] = "[%(asctime)s] - %(levelprefix)s %(message)s"

# 日志设置
import logging.config

LOG_CONFIG = {
    "version": 1,
    "disable_existing_loggers": True,
    # "formatters": {"default": {"format": "[%(asctime)s] [%(process)s] %(levelname)s: %(message)s"}},
    "formatters": {"default": {"format": "[%(asctime)s] [%(process)s] %(levelname)s: %(message)s"}},
    "handlers": {
        "console": {
            "formatter": "default",
            "class": "logging.StreamHandler",
            "stream": "ext://sys.stdout",
            "level": "INFO",
        }
    },
    "root": {"handlers": ["console"], "level": "INFO"},
    "loggers": {
        "gunicorn": {"propagate": True},
        "gunicorn.access": {"propagate": True},
        "gunicorn.error": {"propagate": True},
        "uvicorn": {"propagate": True},
        "uvicorn.access": {"propagate": True},
        "uvicorn.error": {"propagate": True},
    },
}
logging.config.dictConfig(LOG_CONFIG)
logger = logging.getLogger(__name__)

import uvicorn
from fastapi import FastAPI
from cpp import *
from items import *

app = FastAPI(
    title="智能巡检PTZ服务",
    version="0.0.1",
    # openapi_url=None
    docs_url="/docs"
)

lib_cpp = LibCpp()

import json
import os

# 注册信息持久化文件：进程重启后自动恢复节点，避免内存注册表丢失导致 ip not register
NODES_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "registered_nodes.json")


def load_registered_nodes():
    try:
        with open(NODES_FILE, "r", encoding="utf-8") as f:
            nodes = json.load(f)
            return nodes if isinstance(nodes, list) else []
    except Exception:
        return []


def save_registered_node(item: InitNodeReq):
    node = {"ip": item.ip, "uname": item.uname, "passwd": item.passwd, "channel_no": item.channel_no}
    nodes = [n for n in load_registered_nodes()
             if not (n.get("ip") == node["ip"] and n.get("channel_no") == node["channel_no"])]
    nodes.append(node)
    try:
        with open(NODES_FILE, "w", encoding="utf-8") as f:
            json.dump(nodes, f, ensure_ascii=False, indent=2)
    except Exception as e:
        logger.error("保存节点注册信息失败: %s", e)


@app.on_event("startup")
def startup_recover_nodes():
    """ 服务启动时自动恢复上次注册的节点 """
    nodes = load_registered_nodes()
    for n in nodes:
        try:
            lib_cpp.lib_init_node(InitNodeReq(**n))
        except Exception as e:
            logger.error("恢复节点注册失败 %s: %s", n.get("ip"), e)
    if nodes:
        logger.info("已恢复 %d 个摄像机节点注册", len(nodes))


@app.post("/init_node")
def post_init_node(item: InitNodeReq) -> Res:
    """ 初始化设备
    """
    return lib_cpp.lib_init_node(item)


@app.post("/node_state")
def post_node_state(item: NodeSearchReq) -> Res:
    """ 获取实时设备状态
    """
    return lib_cpp.lib_onvif_get_node_state(item)


@app.post("/last_error")
def post_node_last_error(item: NodeSearchReq) -> Res:
    return lib_cpp.lib_onvif_get_node_last_error(item)


@app.post("/node_info")
def post_node_info(item: NodeSearchReq) -> Res:
    return lib_cpp.lib_onvif_get_node_info(item)


@app.post("/node_snapshot_uri")
def post_onvif_get_node_snapshot_uri(item: NodeSearchReq) -> Res:
    return lib_cpp.lib_onvif_get_node_snapshot_uri(item)


@app.post("/node_controller")
def post_onvif_get_node_snapshot_uri(item: NodeControllerReq) -> Res:
    return lib_cpp.lib_onvif_node_controller(item)


""" 生产web服务调用
"""
@app.post("/center/camera/register", response_model=Res[None])
def post_web_node_register(item: InitNodeReq) -> Res:
    """ 注册设备，返回时间由 onvif 登录设备的时间来决定
        注册成功后写入本地持久化文件，服务重启自动恢复
    """
    res = lib_cpp.lib_init_node(item)
    if res.state == 1:
        save_registered_node(item)
    return res


@app.post("/center/camera/state", response_model=Res[NodeState])
def post_web_node_state(item: WebNodePTZFIS) -> Res:
    """ 获取实时设备状态，大约有 2~500 ms 的延时
    """
    return lib_cpp.lib_onvif_get_node_state(NodeSearchReq(ip=item.ip))


@app.post("/center/camera/state_of_all_nodes", response_model=Res[Dict[str, NodeState]])
def post_web_state_of_all_nodes() -> Res[Dict[str, NodeState]]:
    """ 获取所有注册设备的状态(非实时)。
        每个设备都有后端服务，自动更新本身的状态(1分钟内);
        此外，当请求了设备的 "/center/camera/state" ，也将更新状态
    """
    return lib_cpp.lib_onvif_get_state_of_all_nodes()


@app.post("/center/camera/node_info", response_model=Res[NodeInfo])
def post_web_node_info(item: WebNodePTZFIS) -> Res:
    """ 获取设备信息
    """
    return lib_cpp.lib_onvif_get_node_info(NodeSearchReq(ip=item.ip))


@app.post("/center/camera/snapshoturi", response_model=Res[str])
def post_onvif_get_node_snapshot_uri(item: NodeSearchReq) -> Res:
    """ 获取设备的实时图片采集地址
    """
    return lib_cpp.lib_onvif_get_node_snapshot_uri(item)


@app.post("/center/camera/goto", response_model=Res[None])
def post_web_node_goto(item: WebNodeGoto) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=9,
        p=item.p,
        t=item.t,
        z=item.z,
        f=item.f))


@app.post("/center/camera/zero", response_model=Res[None])
def post_web_node_zero(item: WebNodeGoto) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=4,
        p=item.p,
        t=item.t,
        z=item.z,
        f=item.f))


@app.post("/center/camera/left", response_model=Res[None])
def post_web_node_left(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=3))


@app.post("/center/camera/right", response_model=Res[None])
def post_web_node_right(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=5))


@app.post("/center/camera/up", response_model=Res[None])
def post_web_node_up(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=1))


@app.post("/center/camera/down", response_model=Res[None])
def post_web_node_down(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=7))


@app.post("/center/camera/zoom_up", response_model=Res[None])
def post_web_node_zoom_up(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=2))


@app.post("/center/camera/zoom_down", response_model=Res[None])
def post_web_node_zoom_down(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=0))


@app.post("/center/camera/ptz_stop", response_model=Res[None])
def post_web_node_ptz_stop(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=12))


@app.post("/center/camera/focus_up", response_model=Res[None])
def post_web_node_focus_up(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=8))


@app.post("/center/camera/focus_down", response_model=Res[None])
def post_web_node_focus_down(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=6))


@app.post("/center/camera/focus_stop", response_model=Res[None])
def post_web_node_focus_stop(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=13))


@app.post("/center/camera/iris_up", response_model=Res[None])
def post_web_node_iris_up(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=16))


@app.post("/center/camera/iris_down", response_model=Res[None])
def post_web_node_iris_down(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_controller(NodeControllerReq(
        ip=item.ip,
        act_id=15))


@app.post("/center/camera/speed_up", response_model=Res[int])
def post_web_node_speed_up(item: WebNodePTZFIS) -> Res:
    # C++ 层速度约定：0 查询当前档位、101 降档、102 升档、1~8 直接设档
    return lib_cpp.lib_onvif_node_set_speed(NodeSetSpeedReq(
        ip=item.ip,
        opt=102))


@app.post("/center/camera/speed_down", response_model=Res[int])
def post_web_node_speed_down(item: WebNodePTZFIS) -> Res:
    return lib_cpp.lib_onvif_node_set_speed(NodeSetSpeedReq(
        ip=item.ip,
        opt=101))


@app.post("/center/camera/speed_info", response_model=Res[int])
def post_web_node_speed_info(item: NodeSetSpeedReq) -> Res:
    """ 查询/设置云台速度：opt=0 查询，101 降档，102 升档，1~8 设档 """
    return lib_cpp.lib_onvif_node_set_speed(item)


if __name__ == '__main__':
    uvicorn.run(app, host='0.0.0.0', port=8000, log_level="info", timeout_keep_alive=90)
