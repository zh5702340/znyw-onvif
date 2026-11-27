//
// Created by qxx on 2026/2/2.
//

#include <thread>
#include <csignal> // 包含信号处理所需头文件
#include <atomic>
#include <map>
#include <random>
#include "c_abi.h"

bool is_quit = false;

OnvifHandle * get_handle(std::string & ip, std::string & uname, std::string & passwd, int channel_no) {
    return  onvif_create(ip.c_str(), uname.c_str(), passwd.c_str(), channel_no);
}

int get_random_int(int a, int b) {
    std::random_device rd; // 用于播种，通常基于硬件熵源
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> distrib(a, b); // 生成 [1, 100] 范围内的均匀分布整数
    int random_num = distrib(gen);
    return random_num;
}

void t_onvif_act(std::vector<OnvifHandle*> vec_handle, int xid) {
    std::vector<std::string> ips = {"192.168.0.108", "192.168.0.110"};
    std::vector<int> ids = {1, 3, 5, 7};
    std::vector<std::string> actions = {"up", "left", "right", "down"};

    while (!is_quit) {
        int ip_id = get_random_int(0,1);
        auto handle = vec_handle.at(ip_id);
        auto ip_str = ips.at(ip_id);
        auto _act_id = get_random_int(0,3);
        auto act_id = ids.at(_act_id);

        printf("- [%d:%d] - [%s:%s]\n", xid, ip_id, ip_str.c_str(), actions.at(_act_id).c_str());

        onvif_controller(handle, act_id);
        auto sleep_time = get_random_int(500,1500);
        std::this_thread::sleep_for(std::chrono::milliseconds(sleep_time));
        onvif_controller(handle, 12);
        auto between_sleep_time = get_random_int(500,1500);
        std::this_thread::sleep_for(std::chrono::milliseconds(between_sleep_time));
    }

    printf("t_onvif_act quit - %d\n", xid);
}

void t_onvif_state(std::vector<OnvifHandle*> vec_handle) {
    while (!is_quit) {
        auto id = get_random_int(0,1);
        auto handle = vec_handle.at(id);

        char buf[1024];
        auto out_size = onvif_get_state(handle, buf, 1024);
        std::string out(buf, out_size);
        printf("- state: [%d] - [%s]\n", id, out.c_str());

        auto between_sleep_time = get_random_int(3000,5000);
        std::this_thread::sleep_for(std::chrono::milliseconds(between_sleep_time));
    }

    printf("t_onvif_state quit\n");
}

int main() {
    std::string ip0 = "192.168.0.108";
    std::string uname0 = "admin";
    std::string passwd0 = "test@123456";
    std::string ip1 = "192.168.0.110";
    std::string uname1 = "admin";
    std::string passwd1 = "admin123456";

    auto onvif_handle0 = get_handle(ip0, uname0, passwd0, 1);
    auto onvif_handle1 = get_handle(ip1, uname1, passwd1, 1);

    std::vector<OnvifHandle*> vec_handles = {onvif_handle0, onvif_handle1};

    std::thread t_onvif0([=]() {
                t_onvif_act(vec_handles, 0);
            });
    t_onvif0.detach();

    std::thread t_onvif1([=]() {
                t_onvif_act(vec_handles, 1);
            });
    t_onvif1.detach();

    std::thread t_onvif2([=]() {
                t_onvif_state(vec_handles);
            });
    t_onvif2.detach();

    int k = 10;
    for (int i = 1; i <= k; i++) {
        printf("[main] -  [%d/%d]\n", i, k);
        std::this_thread::sleep_for(std::chrono::seconds(10));
    }

    is_quit = true;
    std::this_thread::sleep_for(std::chrono::seconds(5));
    onvif_destroy(onvif_handle0);
    onvif_destroy(onvif_handle1);
}
