//
// Created by qxx on 2026/8/14.
//

#include "onvif_controller.h"

int main(int argc, char* argv[]) {

    std::string ip = "192.168.1.113";
    std::string uname = "admin";
    std::string passwd = "Zcsd@2025";

    OnViF::OnvifController controller(ip, uname, passwd);

    controller.ptz_goto_preset();

}