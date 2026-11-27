import json
import time

import requests as r

ip = '192.168.1.28'
port = "8000"

# ip = '192.168.1.28'
# port = "9997"

dev_ip = '10.187.222.235'
dev_port = '1'

# ip = '192.168.1.200'
# port = "9997"

headers = {
    "Content-Type": "application/json"
}

def test_get_node_state():
    uri = f"http://{ip}:{port}/center/camera/state"
    data = {
        "node": f"{dev_ip}:{dev_port}"
    }

    res = r.post(uri, data=json.dumps(data), headers=headers)
    print("node state: ", res.text)


def test_get_all_node_state():
    uri = f"http://{ip}:{port}/center/camera/state_of_all_nodes"
    res = r.post(uri, headers=headers)
    print("all node state: ", res.text)


def test_get_node_info():
    uri = f"http://{ip}:{port}/center/camera/node_info"
    data = {
        "node": f"{dev_ip}:{dev_port}"
    }

    res = r.post(uri, data=json.dumps(data), headers=headers)
    print("node info: ", res.text)


def test_get_node_snapshoturi():
    uri = f"http://{ip}:{port}/center/camera/snapshoturi"
    data = {
        "node": f"{dev_ip}:{dev_port}"
    }

    res = r.post(uri, data=json.dumps(data), headers=headers)
    print("node snapshoturi: ", res.text)


def test_get_node_ptz():
    uri = f"http://{ip}:{port}/center/camera/snapshoturi"
    data = {
        "node": f"{dev_ip}:{dev_port}"
    }

    res = r.post(uri, data=json.dumps(data), headers=headers)
    print("node snapshoturi: ", res.text)


def test_goto():
    uri = f"http://{ip}:{port}/center/camera/goto"
    data = {
        "node": f"{dev_ip}:{dev_port}",
        "p": 0.609944,
        "t": 0.663273,
        "z": 0.425,
        "f": 0.458461,
    }
    res = r.post(uri, data=json.dumps(data), headers=headers)
    print("node got: ", res.text)


def test_iris():
    uri = f"http://{ip}:{port}/center/camera/iris_up"
    # uri = f"http://{ip}:{port}/center/camera/iris_down"
    data = {
        "node": f"{dev_ip}:{dev_port}"
    }

    res = r.post(uri, data=json.dumps(data), headers=headers)
    print("node got: ", res.text)


def test_alive():
    uri = f"http://{ip}:{port}/center/camera/check_alive"
    res = r.get(uri, headers=headers)
    print("check alive: ", res.text)


def test_move():
    data = {"node": f"{dev_ip}:{dev_port}"}
    uri_stop = f"http://{ip}:{port}/center/camera/ptz_stop"

    uri_acts = ["up", "down", "left", "right"]

    # 上下左右
    for uri_act in uri_acts:
        uri = f"http://{ip}:{port}/center/camera/{uri_act}"
        res = r.post(uri, data=json.dumps(data), headers=headers)
        print(f"{uri_act}: {res}")
        time.sleep(1)
        res = r.post(uri_stop, data=json.dumps(data), headers=headers)
        time.sleep(1)

    # goto
    test_goto()

if __name__ == '__main__':
    # test_get_node_state()
    # test_get_all_node_state()
    # test_get_node_info()
    # test_get_node_snapshoturi()
    # test_goto()

    # for i in range(10):
    #     time.sleep(1)
    #     test_get_node_state()

    # test_iris()

    # test_alive()

    # test_move()
    for i in range(6):
        # time.sleep(1)
        test_alive()