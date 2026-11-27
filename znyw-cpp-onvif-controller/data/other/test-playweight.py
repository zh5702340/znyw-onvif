import csv
from playwright.sync_api import sync_playwright
from traceback import format_exc

red_start = "\033[31m"
reset_color = "\033[0m"

"""
pyinstaller.exe -F .\test-playweight.py -i .\cam.ico -n cam-web-change.exe
"""

def start_browser():
    p = sync_playwright().start()

    browser = p.firefox.launch(headless=False)
    page = browser.new_page()
    page.goto("https://www.bing.com")
    page.fill("input[name='q']", "Python 自动化")
    page.press("input[name='q']", "Enter")
    browser.close()

    p.stop()


def read_csv(csv_file):
    try:
        with open(csv_file, mode="r", encoding="utf8") as f:
            content = f.readlines()
            content = [line.replace("\n", "").split(",") for line in content]
            lens = len(content) - 1
        return 1, lens, content
    except:
        print(f"{red_start}csv文件格式错误或文件不存在{reset_color}\n", format_exc())
        return 0, None, None


def write_csv(csv_file, tasks_list):
    try:
        text = "".join(tasks_list)
        with open(csv_file, mode="w", encoding="utf-8") as f:
            f.write(text)
        return 1
    except:
        print(f"{red_start}csv文件格式错误或文件不存在{reset_color}\n", format_exc())
        return 0


class DoSomethingForCamWeb(object):
    def __init__(self):
        self.init_xpath()

        epath = "/usr/bin/chromium"

        self.p = sync_playwright().start()
        # self.browser = self.p.firefox.launch(headless=False)
        # self.browser = self.p.chromium.launch(channel="msedge",headless=False)
        self.browser = self.p.chromium.launch(executable_path=epath,headless=False)
        self.page = self.browser.new_page()
        self.page.wait_for_load_state("load")

    def init_xpath(self):
        pass

    def close(self):
        self.browser.close()
        self.p.stop()

    def dh_login(self, ip, uname, passwd):
        url = f"http://{ip}"
        self.page.goto(url)
        pass

    def dh_set_onvif(self):
        pass

    def dh_set_onvif_count(self, onvif_uname, onvif_passwd):
        pass

    def dh_main(self, ip, uname, passwd, onvif_uname, onvif_passwd):
        self.dh_login(ip, uname, passwd)
        self.page.wait_for_timeout(3)
        self.dh_set_onvif()
        self.dh_set_onvif_count(onvif_uname, onvif_passwd)


def dh_run():
    Browser = DoSomethingForCamWeb()

    csv_file = "./camips.csv"
    csv_read_state, csv_lens, content = read_csv(csv_file)

    if csv_read_state == 0:
        return

    for i, row in enumerate(content):
        if i == 0:
            continue

        brand, ip, web_uname, web_passwd, onvif_uname, onvif_paswd, state = row[:7]
        now_state = "working" if state != "Done" else "Done"
        print(f"[{i}/{csv_lens}] - {brand} - {ip} - {now_state} ..")

        if now_state == "Done":
            # content[i][5] = ""
            # print("\t Done ..")
            continue
        else:
            try:
                # 浏览器执行
                content[i][6] = "Done"
                print("\t Done ..")
            except:
                continue


    # 写 csv
    content = [",".join(line) + "\n" for line in content]

    write_state = write_csv(csv_file, content)

    Browser.page.wait_for_timeout(5000)
    Browser.close()


if __name__ == '__main__':
    dh_run()