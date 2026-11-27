//
// Created by qxx on 2026/3/16.
//

#include "onvif_web.h"

namespace OnViF {
    WebOnvifController::WebOnvifController() {
        // 启动状态 loop
        std::thread t_loop_state([=] {
            t_fetch_nodes_state();
        });
        t_loop_state.detach();
    };

    WebOnvifController::~WebOnvifController() = default;

    bool WebOnvifController::init_node(std::string &ip, std::string &uname, std::string &passwd, int channel_no) {
        auto node_key = ip + ":" + std::to_string(channel_no);

        {   // 带锁查询
            std::shared_lock<std::shared_mutex> lk(g_state_mtx);
            auto it = map_onvif_node.find(node_key);
            if (it != map_onvif_node.end()) {
                printf("%s 已经存在\n", node_key.c_str());
                return true;
            }
        }

        // 首次先写状态
        runtimePTZstate node_state;
        node_state.P = 0.0;
        node_state.T = 0.0;
        node_state.Z = 0.0;
        node_state.is_idle = false;
        node_state.is_ptz = false;
        node_state.state = 0;
        node_state.relogin_times = 0;
        {
            std::unique_lock<std::shared_mutex> lk(g_state_mtx);
            map_onvif_state_of_all_nodes.insert_or_assign(node_key, node_state);
        }

        try {
            // 注册
            auto node = std::make_unique<OnvifController>(ip, uname, passwd, channel_no);

            {   // 带锁，写 node
                std::unique_lock<std::shared_mutex> lk(g_state_mtx);
                map_onvif_node.insert_or_assign(node_key, std::move(node));
            }
        } catch (std::exception &e) {
            printf("WebOnvifController %s init err: %s \n", node_key.c_str(), e.what());
            // 清理注册前写入的占位状态，避免残留无实际节点的状态项
            std::unique_lock<std::shared_mutex> lk(g_state_mtx);
            map_onvif_state_of_all_nodes.erase(node_key);
            return false;
        }

        return true;
    }

    std::string WebOnvifController::node_capture_frame(const std::string &node_key) {
        OnvifController *node = nullptr;
        {
            std::shared_lock<std::shared_mutex> lk(g_state_mtx);
            auto it = map_onvif_node.find(node_key);
            if (it == map_onvif_node.end()) {
                return "ip not register";
            }

            node = it->second.get();
        }

        return node->capture_frame();
    }

    std::string WebOnvifController::node_get_last_error(const std::string &node_key) {
        OnvifController *node = nullptr;

        {
            std::shared_lock<std::shared_mutex> lk(g_state_mtx);
            auto it = map_onvif_node.find(node_key);
            if (it == map_onvif_node.end()) {
                return "ip not register";
            }

            node = it->second.get();
        }

        return node->get_last_error();
    }

    std::string WebOnvifController::node_get_onvif_info(const std::string &node_key) {
        OnvifController *node = nullptr;

        {
            std::shared_lock<std::shared_mutex> lk(g_state_mtx);
            auto it = map_onvif_node.find(node_key);
            if (it == map_onvif_node.end()) {
                return "ip not register";
            }

            node = it->second.get();
        }

        return node->get_onvif_info();
    }

    std::string WebOnvifController::node_get_rt_state(const std::string &node_key) {
        OnvifController *node = nullptr;

        {
            std::shared_lock<std::shared_mutex> lk(g_state_mtx);
            auto it = map_onvif_node.find(node_key);
            if (it == map_onvif_node.end()) {
                return "ip not register";
            }

            node = it->second.get();
        }

        return node->get_rt_state();
    }

    std::string WebOnvifController::get_state_of_all_nodes() {
        std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
        nlohmann::json j = map_onvif_state_of_all_nodes;
        return j.dump();
    }

    void WebOnvifController::set_quit() {
        std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);

        for (auto &it: map_onvif_node) {
            it.second->set_quit();
        }
        is_quit.store(true, std::memory_order_release);
    }

    void WebOnvifController::t_fetch_nodes_state() {
        while (!is_quit.load(std::memory_order_relaxed)) {
            std::this_thread::sleep_for(std::chrono::seconds(10));

            // 遍历期间必须持有写锁：init_node 会并发插入节点，旧实现无锁遍历 std::map 属于未定义行为
            std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
            for (auto &it: map_onvif_node) {
                auto &node_key = it.first;
                // 拷贝节点状态时持有节点自身的锁，与后台状态刷新线程互斥
                std::lock_guard<std::shared_mutex> node_state_lock(it.second->g_state_mtx);
                map_onvif_state_of_all_nodes.insert_or_assign(node_key, it.second->runtime_ptz_state);
            }
        }
    }

    int WebOnvifController::node_pt_speed_set(const std::string &node_key, int opt) {
        OnvifController *node = nullptr;

        {
            std::shared_lock<std::shared_mutex> lk(g_state_mtx);
            auto it = map_onvif_node.find(node_key);
            if (it == map_onvif_node.end()) {
                return 0;
            }

            node = it->second.get();
        }

        return node->pt_speed_set(opt);
    }

    std::string WebOnvifController::node_cam_action_controller(std::string &node_key, int act_id, float p, float t, float z, float f) {
        OnvifController *node = nullptr;

        {
            std::shared_lock<std::shared_mutex> lk(g_state_mtx);
            auto it = map_onvif_node.find(node_key);
            if (it == map_onvif_node.end()) {
                return "ip not register";
            }

            node = it->second.get();
        }

        // 返回空串表示成功；失败时返回错误信息（旧实现丢弃执行结果，失败也返回成功）
        const bool ok = node->cam_action_controller(act_id, p, t, z, f);
        if (ok) return "";
        auto err = node->get_last_error();
        return err.empty() ? "ptz control failed" : err;
    }
}