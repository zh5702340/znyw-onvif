//
// Created by qxx on 2025/12/26.
//

#include "../src/onvif_controller.h"

int main() {
    std::string ip = "192.168.0.112";
    std::string uname = "admin";             // 此处为 onvif 的账号，非登录账号，需设置
    std::string passwd = "test@123456";

    // std::string ip = "192.168.0.109";
    // std::string uname = "admin";
    // std::string passwd = "test@123456";

    // std::string ip = "192.168.0.108";
    // std::string uname = "admin";
    // std::string passwd = "test@123456";

    OnViF::OnvifController onvif_controller(ip, uname, passwd);
    // onvif_controller.set_show();

}