//
// Created by qxx on 2025/12/19.
//

#include <iostream>
#include <thread>

#include "c_abi.h"

int main() {
    std::string ip = "4.23.4.206";
    std::string uname = "admin";
    std::string passwd = "Znyw@.124";
    int channel_no = 1;

    // std::string ip = "192.168.0.108";
    // std::string uname = "onvif";
    // std::string passwd = "test@123456";
    // int channel_no = 1;

    auto onvif_handle = onvif_create(
            ip.c_str(), uname.c_str(), passwd.c_str(), channel_no);

    printf("all done .. %p\n", onvif_handle);

    for (auto i = 0; i < 100; i++) {
        int buf_size = 1024;
        char out_buf[buf_size];
        auto ret = onvif_get_state(onvif_handle, out_buf, buf_size);
        std::string out(out_buf, ret);
        std::cout << out << std::endl;
        onvif_controller(onvif_handle, 3);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        onvif_controller(onvif_handle, 12);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    onvif_destroy(onvif_handle);
}