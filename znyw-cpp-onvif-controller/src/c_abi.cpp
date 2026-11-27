//
// Created by qxx on 2025/12/17.
//

#include "c_abi_onvif.h"
#include "onvif_controller.h"
#include "onvif_web.h"

int for_res(std::string &res, char *buf, int buf_size) {
    const auto out_size = static_cast<int>(res.size());
    if (out_size >= static_cast<size_t>(buf_size)) {
        return -out_size; // 缓冲区太小
    }

    std::strncpy(buf, res.c_str(), buf_size - 1);
    buf[buf_size - 1] = '\0'; // 确保结尾
    return out_size;
}

extern "C" {
// std::mutex g_lock;

OnvifHandle *onvif_create(const char *ip, char *uname, char *passwd, int channel_no) {
    try {
        std::string _ip(ip);
        std::string _uname(uname);
        std::string _passwd(passwd);
        return reinterpret_cast<OnvifHandle *>(new OnViF::OnvifController(_ip, _uname, _passwd, channel_no));
    } catch (const std::exception &e) {
        printf("onvif_create error: \n\tip=%s\n\tuname=%s\n\tpasswd=%s\n\tchannel_no=%d\n",
               ip, uname, passwd, channel_no);
        printf("\t%s\n", e.what());
        return nullptr;
    }
}

void onvif_destroy(OnvifHandle *onvif_handle) {
    if (onvif_handle) {
        delete reinterpret_cast<OnViF::OnvifController *>(onvif_handle);
    }
}

int onvif_get_state(OnvifHandle *onvif_handle, char *out_buf, const int buf_size) {
    // std::lock_guard<std::mutex> lock(g_lock);
    try {
        auto state_str = reinterpret_cast<OnViF::OnvifController *>(onvif_handle)->get_rt_state();
        return for_res(state_str, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("onvif_get_state error: \n\t%s\n", e.what());
        return 0;
    }
}

int onvif_get_last_error(OnvifHandle *onvif_handle, char *out_buf, const int buf_size) {
    // std::lock_guard<std::mutex> lock(g_lock);
    try {
        auto last_error = reinterpret_cast<OnViF::OnvifController *>(onvif_handle)->get_last_error();
        return for_res(last_error, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("onvif_get_last_error error: \n\t%s\n", e.what());
        return 0;
    }
}

int onvif_get_snapshot_uri(OnvifHandle *onvif_handle, char *out_buf, const int buf_size) {
    // std::lock_guard<std::mutex> lock(g_lock);
    try {
        auto snapshot_uri = reinterpret_cast<OnViF::OnvifController *>(onvif_handle)->capture_frame();
        return for_res(snapshot_uri, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("onvif_get_snapshot_uri error: \n\t%s\n", e.what());
        return 0;
    }
}

bool onvif_controller(OnvifHandle *onvif_handle, int act_id, float p, float t, float z, float f) {
    // std::lock_guard<std::mutex> lock(g_lock);
    try {
        return reinterpret_cast<OnViF::OnvifController *>(onvif_handle)->cam_action_controller(act_id, p, t, z, f);
    } catch (const std::exception &e) {
        printf("onvif_get_info error: \n\t%s\n", e.what());
        return false;
    }
}

int onvif_set_speed(OnvifHandle *onvif_handle, int opt) {
    try {
        return reinterpret_cast<OnViF::OnvifController *>(onvif_handle)->pt_speed_set(opt);
    } catch (const std::exception &e) {
        printf("onvif_set_speed error: \n\t%s\n", e.what());
        return false;
    }

}

int onvif_get_info(OnvifHandle *onvif_handle, char *out_buf, const int buf_size) {
    try {
        auto onvif_info_str = reinterpret_cast<OnViF::OnvifController *>(onvif_handle)->get_onvif_info();
        return for_res(onvif_info_str, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("onvif_get_info error: \n\t%s\n", e.what());
        return 0;
    }
}

// 多节点管理统一使用带锁的 WebOnvifController（节点 key 为 ip:channel_no）
// 旧的 MasterOnvifController 对 map 并发读写无保护，且不支持同 IP 多通道，已弃用
static OnViF::WebOnvifController *as_web(MasterOnvifHandle *handle) {
    return reinterpret_cast<OnViF::WebOnvifController *>(handle);
}

// 异常时把错误信息写入缓冲区，便于上层展示，不再静默返回空
static int for_err(const char *what, char *out_buf, int buf_size) {
    std::string err = what ? what : "unknown error";
    return for_res(err, out_buf, buf_size);
}

MasterOnvifHandle *master_onvif_create() {
    return reinterpret_cast<MasterOnvifHandle *>(new OnViF::WebOnvifController());
}

void master_onvif_destroy(MasterOnvifHandle *master_onvif_handle) {
    if (master_onvif_handle) {
        delete as_web(master_onvif_handle);
    }
}

bool init_node(MasterOnvifHandle *master_onvif_handle, const char *ip, char *uname, char *passwd, int channel_no) {
    try {
        std::string ip_str(ip);
        std::string uname_str(uname);
        std::string passwd_str(passwd);
        return as_web(master_onvif_handle)->init_node(ip_str, uname_str, passwd_str, channel_no);
    } catch (const std::exception &e) {
        printf("init_node error: \n\t%s\n", e.what());
        return false;
    }
}

int onvif_get_node_state(MasterOnvifHandle *master_onvif_handle, const char *ip, char *out_buf, int buf_size) {
    try {
        std::string ip_str(ip);
        auto res_str = as_web(master_onvif_handle)->node_get_rt_state(ip_str);
        return for_res(res_str, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("node_onvif_get_state error: \n\t%s\n", e.what());
        return for_err(e.what(), out_buf, buf_size);
    }
}

int onvif_get_node_last_error(MasterOnvifHandle *master_onvif_handle, const char *ip, char *out_buf, int buf_size) {
    try {
        std::string ip_str(ip);
        auto res_str = as_web(master_onvif_handle)->node_get_last_error(ip_str);
        return for_res(res_str, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("node_onvif_get_last_error error: \n\t%s\n", e.what());
        return for_err(e.what(), out_buf, buf_size);
    }
}

int onvif_get_node_info(MasterOnvifHandle *master_onvif_handle, const char *ip, char *out_buf, int buf_size) {
    try {
        std::string ip_str(ip);
        auto res_str = as_web(master_onvif_handle)->node_get_onvif_info(ip_str);
        return for_res(res_str, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("node_onvif_get_info error: \n\t%s\n", e.what());
        return for_err(e.what(), out_buf, buf_size);
    }
}

int onvif_get_node_snapshot_uri(MasterOnvifHandle *master_onvif_handle, const char *ip, char *out_buf, int buf_size) {
    try {
        std::string ip_str(ip);
        auto res_str = as_web(master_onvif_handle)->node_capture_frame(ip_str);
        return for_res(res_str, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("node_onvif_get_snapshot_uri error: \n\t%s\n", e.what());
        return for_err(e.what(), out_buf, buf_size);
    }
}

bool onvif_node_controller(MasterOnvifHandle *master_onvif_handle, const char *ip, int act_id, float p, float t,
                           float z, float f) {
    try {
        std::string ip_str(ip);
        // WebOnvifController 返回空串表示成功，非空为错误信息
        auto res = as_web(master_onvif_handle)->node_cam_action_controller(ip_str, act_id, p, t, z, f);
        return res.empty();
    } catch (const std::exception &e) {
        printf("node_onvif_controller error: \n\t%s\n", e.what());
        return false;
    }
}

int onvif_set_node_speed(MasterOnvifHandle *master_onvif_handle, const char * ip, const int opt) {
    try {
        std::string ip_str(ip);
        return as_web(master_onvif_handle)->node_pt_speed_set(ip_str, opt);
    } catch (const std::exception &e) {
        printf("node_onvif_set_speed error: \n\t%s\n", e.what());
        return 0;
    }
}


int onvif_get_state_of_all_nodes(MasterOnvifHandle *master_onvif_handle, char *out_buf, int buf_size) {
    try {
        auto res = as_web(master_onvif_handle)->get_state_of_all_nodes();
        return for_res(res, out_buf, buf_size);
    } catch (const std::exception &e) {
        printf("node_onvif_get_state_of_all_nodes error: \n\t%s\n", e.what());
        return for_err(e.what(), out_buf, buf_size);
    }
}
}
