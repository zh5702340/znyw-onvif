from copy import deepcopy
from time import sleep

import requests as r
import numpy as np
import threading
import yaml
import random
import json

ptz_req_json = {
    "ip": "192.168.0.108",
    "act_id": 3,
    "p": 0,
    "t": 0,
    "z": 0,
    "f": 0
}

init_req_json = {
    "ip": "192.168.0.108",
    "uname": "",
    "passwd": "",
    "channel_no": 1,
}

search_req_json = {
    "ip": "192.168.0.108"
}

account_list = [
    ["192.168.0.108", "admin", "test@123456", "1"],
    # ["192.168.0.110", "admin", "admin123456", "1"]
]

act_list = [1, 3, 5, 7]
stop_id = 12
max_between_press_time = 5000
max_between_ptz_time = 1500

def thread_test_tid(tid, account):
    ip, uname, passwd, channel_no = account

    req_init = deepcopy(init_req_json)
    req_init["ip"] = ip
    req_init["uname"] = uname
    req_init["passwd"] = passwd
    req_init["channel_no"] = int(channel_no)

    init_uri = f"http://192.168.0.28:10102/init_node"
    act_uri = f"http://192.168.0.28:10102/node_controller"
    state_uri = f"http://192.168.0.28:10102/node_state"

    res = r.post(init_uri, data=json.dumps(req_init)).content.decode("utf8")
    print(res)
    sleep(5)

    random_req = deepcopy(ptz_req_json)
    random_req["ip"] = ip
    random_req_search = deepcopy(search_req_json)
    random_req_search["ip"] = ip

    while True:
        if np.random.randint(0, 100) % 5 == 0:
            try:
                res = r.post(state_uri, json=random_req, timeout=10)
                print(f"- [{tid}] - [{ip}] - [查询] - [{res.text}]")
            except Exception as e:
                print(f"- [{tid}] - [{ip}] - [查询] - ", e)
            continue


        random_act = int(np.random.choice(act_list))
        random_req["act_id"] = random_act

        try:
            res = r.post(act_uri, json=random_req, timeout=10)
            print(f"- [{tid}] - [{ip}] - [{random_act}] - [{res.text}]")
        except Exception as e:
            print(f"- [{tid}] - [{ip}] - [{random_act}] - ", e)


        sleep_ts = np.random.randint(1000, max_between_press_time) / 1000
        sleep(sleep_ts)

        random_req["act_id"] = stop_id
        try:
            res = r.post(act_uri, json=random_req, timeout=10)
            print(f"- [{tid}] - [{ip}] - [stop] - [{res.text}]")
        except Exception as e:
            print(f"- [{tid}] - [{ip}] - [stop] - ", e)

        sleep_ts = np.random.randint(500, max_between_ptz_time) / 1000
        sleep(sleep_ts)


def thread_test():
    task_lens = len(account_list)

    k = 3

    txs = task_lens * k

    t_list = []

    for i in range(txs):
        idx = txs % k
        t = threading.Thread(target=thread_test_tid, args=(i, account_list[idx]))
        t_list.append(t)
        t.start()

    for t in t_list:
        t.join()


if __name__ == '__main__':
    thread_test()