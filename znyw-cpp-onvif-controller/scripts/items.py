import pydantic
from pydantic import BaseModel, Field, ConfigDict
from typing import Generic, TypeVar, Optional, Dict, List

pydantic_version = pydantic.VERSION[0]

T = TypeVar('T')


class InitNodeReq(BaseModel):
    ip: str = ""
    uname: str = ""
    passwd: str = ""
    channel_no: int = 1


class NodeControllerReq(BaseModel):
    ip: str
    act_id: int
    p: float = 0.0
    t: float = 0.0
    z: float = 0.0
    f: float = 0.0


class NodeSearchReq(BaseModel):
    ip: str
    channel_no: int = 1


class Res(BaseModel, Generic[T]):
    ts: int = 0
    state: int = 0
    msg: str = ""
    data: Optional[T] = None


class NodeState(BaseModel):
    P: float = 0.0
    T: float = 0.0
    Z: float = 0.0
    F: float = 0.0
    is_idle: bool = False
    state: int = Field(
        0,
        description="""状态码说明：
        -4: 账号密码错误;
        -3: 超时，可能是网络问题，也可能是设备刚刚离线;
        -2: 主机离线;
        -1: 设备离线;
        0: 连接中;
        1: 在线;
        2: 通道号不存在""",
    )
    relogin_times: int = 0
    is_ptz: bool = True


class NodeLastError(BaseModel):
    error: str


class NodeInfo(BaseModel):
    HardwareId: str = ""
    Model: str = ""
    Manufacturer: str = ""
    SerialNumber: str = ""
    FirmwareVersion: str = ""


class NodeSnapshot(BaseModel):
    uri: str


class WebNodeGoto(BaseModel):
    ip: str
    p: float
    t: float
    z: float
    f: float = 0.0


class WebNodePTZFIS(BaseModel):
    ip: str


class NodeSetSpeedReq(BaseModel):
    ip: str
    opt: int = Field(
        0,
        description="0: 查询当前档位; 101: 降档; 102: 升档; 1~8: 直接设置档位"
    )


def parser_node_state(item: NodeState):
    """
    state =
    -4: 账号密码错误
    -3: 超时，可能是网络问题，也可能是设备刚刚离线;
    -2: 主机离线；
    -1：设备离线；
    0: 连接中;
    1: 在线;
    2: 通道号不存在;
    """
    dev_state = item.state
    ptz_state = "闲" if item.is_idle else "忙"
    can_get_frame = True if dev_state == 1 else False

    dev_state_dict = {
        -4: "账号密码错误",
        -3: "超时",
        -2: "主机离线",
        -1: "设备离线",
        0: "连接中",
        1: "在线",
        2: "通道号不存在"
    }

    return dev_state_dict[dev_state], ptz_state, can_get_frame

if __name__ == '__main__':
    print(pydantic_version)
