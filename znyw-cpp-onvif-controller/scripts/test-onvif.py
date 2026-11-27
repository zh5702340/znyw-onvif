import ctypes
from ctypes import c_char_p, c_void_p, c_int
import threading
from time import sleep
import numpy as np

cam_list = [
    ["192.168.0.108", "admin", "test@123456", 1],
    ["192.168.0.109", "admin", "test@123456", 1],
]

class cam():
    def __init__(self, ip, uname, passwd, channel_no):
        self.ip = ip.encode("utf-8")
        self.uname = uname.encode("utf-8")
        self.passwd = passwd.encode("utf-8")
        self.channel_no = channel_no
        self.lib = ctypes.CDLL('../cmake-build-release/libonvif.so')
        self.lib.onvif_create.argtypes = [c_char_p, c_char_p, c_char_p, c_int]
        self.lib.onvif_create.restype = c_void_p
        self.lib.onvif_get_state.argtypes = [c_void_p, c_char_p, c_int]
        self.lib.onvif_get_state.restype = c_int

        self.p = self.lib.onvif_create(
            self.ip,
            self.uname,
            self.passwd,
            self.channel_no
        )

    def onvif_get_state(self):
        # buf = ctypes.create_string_buffer(1024)
        buf = ctypes.create_string_buffer(1024)
        buf_size = self.lib.onvif_get_state(self.p, buf, 1024)
        res = buf.raw[:buf_size].decode('utf-8')
        return res

    def onvif_get_state2(self, buf):
        buf_size = self.lib.onvif_get_state(self.p, buf, 1024)
        res = buf.raw[:buf_size].decode('utf-8')
        return res

class TestOnVIF():
    def __init__(self, ip, uname, passwd, channel_no):
        self._cam = cam(ip, uname, passwd, channel_no)
        self.buf = ctypes.create_string_buffer(1024)
        sleep(3)

    def get_state(self, tid):
        while True:
            res = self._cam.onvif_get_state()
            print(f"{tid} - {res}\n")
            times = np.random.randint(3000, 5000) / 1000
            sleep(times)

    def get_state2(self, tid):
        while True:
            res = self._cam.onvif_get_state2(self.buf)
            print(f"{tid} - {res}\n")
            sleep(.5)


    def run(self):
        t_list = []
        for i in range(10):
            t = threading.Thread(target=self.get_state, args=(i,))
            t_list.append(t)
            t.start()


        for t in t_list:
            t.join()

    def run2(self):
        t_list = []
        for i in range(10):
            t = threading.Thread(target=self.get_state2, args=(i,))
            t_list.append(t)
            t.start()


        for t in t_list:
            t.join()

if __name__ == '__main__':
    # X = TestOnVIF("192.168.0.108", "admin", "test@123456", 1)
    X = TestOnVIF("192.168.0.109", "admin", "admin123456", 1)
    X.run()
    # X.run2()
