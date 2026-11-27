//
// Created by qxx on 2026/1/22.
//


#include <thread>
#include "../src/onvif_controller.h"

int main(int argc, char* argv[]) {
    int channel_no = 1;
    std::string ip;
    std::string uname = "admin";
    std::string passwd = "csg300222";

    if (argc == 1) {
        ip = "192.168.1.210";
        uname = "admin";
        passwd = "Zcsd@2025";

        // ip = "192.168.1.112";
        // uname = "admin";
        // passwd = "test@123456";

        // ip = "192.168.1.113";
        // uname = "admin";
        // passwd = "Zcsd@2025";

    } else {
        ip = argv[1];
        auto channel_no_str = argv[2];
        channel_no = std::stoi(channel_no_str);
    }

    // std::string ip = "192.168.1.113";
    // std::string uname = "admin";
    // std::string passwd = "Zcsd@2025";

    OnViF::OnvifController controller(ip, uname, passwd, channel_no);

    // controller.set_is_show(true);

    // while (true) {
    for (int i = 0; i < 15 ; i++) {
        printf("i: %d\n", i);
        auto ptz_state = controller.runtime_status();
        printf("\t(%d) - P:[%f] - T:[%f] - Z:[%f] - F[%f] - IDLE:[%d] - state:[%d] - relogin: [%lu]\n", i,
        controller.runtime_ptz_state.P, controller.runtime_ptz_state.T,
        controller.runtime_ptz_state.Z, controller.runtime_ptz_state.F,
        controller.runtime_ptz_state.is_idle,
        controller.runtime_ptz_state.state,
        controller.runtime_ptz_state.relogin_times
        );
        if (i == 2) controller.cam_action_controller(7);
        std::this_thread::sleep_for(std::chrono::seconds(10));
    }

    // controller.cam_action_controller(7);
}