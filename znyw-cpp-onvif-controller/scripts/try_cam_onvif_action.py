from copy import deepcopy
from time import sleep

import requests as r
import numpy as np
import threading
import yaml
import random

# pyinstaller.exe -F .\try_cam_onvif_action.py -i .\onvif.ico -n try_cam_onvif_action.exe

req_json = {
    "ip": "",
    "password": "",
    "channelNo": 1,
    "channelId": "",
    "username": "admin",
}


def thread_test_tid(tid, account):
    ip, channel_id, uname, passwd, channel_no = account

    req = deepcopy(req_json)
    req["ip"] = ip
    req["username"] = uname
    req["password"] = passwd
    req["channelId"] = channel_id
    req["channelNo"] = int(channel_no)

    stop_uri = root_uri + stop_str
    while True:
        act = np.random.choice(action_list)
        act_uri = root_uri + act
        try:
            res = r.post(act_uri, json=req, timeout=10)
            print(f"- [{tid}] - [{ip}] - [{act}] - [{res.text}]")
        except Exception as e:
            print(f"- [{tid}] - [{ip}] - [{act}] - ", e)


        sleep_ts = np.random.randint(500, act_time) / 1000
        sleep(sleep_ts)

        try:
            res = r.post(stop_uri, json=req, timeout=10)
            print(f"- [{tid}] - [{ip}] - [{stop_str}] - [{res.text}]")
        except Exception as e:
            print(f"- [{tid}] - [{ip}] - [{stop_str}] - ", e)

        sleep_ts = np.random.randint(300, between_time) / 1000
        sleep(sleep_ts)


def parer_task():
    global root_uri, action_list, stop_str, account_list, act_time, between_time
    content = yaml.safe_load(open("./cam_ip_list.yaml", "r", encoding="utf-8"))
    root_uri = content["WEB_SERVER_URI"]
    action_list = content["ACTION"]
    stop_str = content["STOP"][0]
    account_list = content["LIST"]
    act_time = int(content["ACT_BUTTON_PRESS_TIME"][0])
    between_time = int(content["TIME_BETWEEN_ACTION"][0])


def thread_test():
    parer_task()
    task_lens = len(account_list)

    t_list = []

    for i in range(task_lens):
        t = threading.Thread(target=thread_test_tid, args=(i, account_list[i]))
        t_list.append(t)
        t.start()

    for t in t_list:
        t.join()



if __name__ == '__main__':
    thread_test()