import requests as r
import json

from time import sleep


port = 8000

def test_init_node():
    req = {
        "ip": "192.168.0.108",
        "uname": "admin",
        "passwd": "test@123456",
        "channel_no": 1
    }

    uri = f"http://127.0.0.1:{port}/init_node"

    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)

def test_init_node2():
    req = {
        "ip": "192.168.0.109",
        "uname": "admin",
        "passwd": "admin123456",
        "channel_no": 1
    }

    uri = f"http://127.0.0.1:{port}/init_node"

    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)

def test_node_state():
    req = {
        "ip": "192.168.0.108",
    }

    uri = f"http://127.0.0.1:{port}/node_state"

    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)



def test_node_last_error():
    req = {
        "ip": "192.168.0.108",
    }

    uri = f"http://127.0.0.1:{port}/last_error"

    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)


def test_node_info():
    req = {
        "ip": "192.168.0.108",
    }

    uri = f"http://127.0.0.1:{port}/node_info"

    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)


def test_node_snapshot_uri():
    req = {
        "ip": "192.168.0.108",
    }

    uri = f"http://127.0.0.1:{port}/node_snapshot_uri"

    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)


def test_node_controller():
    req = {
        "ip": "192.168.0.108",
        "act_id": 3,
        "p": 0,
        "t": 0,
        "z": 0,
        "f": 0
    }

    uri = f"http://127.0.0.1:{port}/node_controller"

    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)

    sleep(3)
    req["act_id"] = 12
    res = r.post(uri, data=json.dumps(req)).content.decode("utf8")
    print(res)


if __name__ == '__main__':
    # test_init_node()
    # sleep(5)
    # test_init_node2()
    test_node_state()
    sleep(1)
    # test_node_last_error()
    # sleep(1)
    # test_node_info()
    # sleep(1)
    # test_node_snapshot_uri()
    # sleep(1)
    # test_node_controller()
