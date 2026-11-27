//
// Created by qxx on 2026/3/16.
//

#ifndef CPP_ONVIF_CONTROLLER_ONVIF_WEB_H
#define CPP_ONVIF_CONTROLLER_ONVIF_WEB_H

#pragma once
#include <map>
#include <memory>
#include <shared_mutex>
#include <string>

#include "onvif_struct.h"
#include "onvif_controller.h"


namespace OnViF {
    class WebOnvifController {
    public:
        WebOnvifController();

        ~WebOnvifController();

    public:
        bool init_node(std::string &ip, std::string &uname, std::string &passwd, int channel_no = 1);

        std::string node_capture_frame(const std::string &node_key);

        std::string node_get_last_error(const std::string &node_key);

        std::string node_get_onvif_info(const std::string &node_key);

        std::string node_get_rt_state(const std::string &node_key);
        // void node_get_rt_state(std::string &ip, runtimePTZstate * pt_zstate);

        std::string get_state_of_all_nodes();

        void set_quit();

        void t_fetch_nodes_state();

        // PT 速度调整
        // 0: -; 1: +;
        // 返回 1 ~ 8 速度档位
        int node_pt_speed_set(const std::string &node_key, int opt=0);

        std::string node_cam_action_controller(std::string & node_key, int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);

    private:
        std::atomic<bool> is_quit = false;

        mutable std::shared_mutex g_state_mtx;
        std::map<std::string, std::unique_ptr<OnvifController>> map_onvif_node;
        std::map<std::string, runtimePTZstate> map_onvif_state_of_all_nodes;
    };


}

#endif //CPP_ONVIF_CONTROLLER_ONVIF_WEB_H