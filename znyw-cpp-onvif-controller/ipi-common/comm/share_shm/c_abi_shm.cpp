//
// Created by qxx on 2026/3/3.
//

// #include <json.hpp>
#include "c_abi_shm.h"
#include <dh_sdk.h>


struct StBaseRes {
    int64_t ts = 0; // 时间戳
    int state = 0; // 状态 0:失败；1:成功
    std::string msg; // 仅当状态为 0 时，可能会有异常说明
};

void to_json(nlohmann::json &j, const StBaseRes &a) {
    j = nlohmann::json{
        {"ts", a.ts},
        {"state", a.state},
        {"msg", a.msg},
    };
}

struct StSetNodeCollectionStateReq {
    std::string ip;
    std::string collection;
    bool state;
};

void from_json(const nlohmann::json &j, StSetNodeCollectionStateReq &a) {
    j.at("ip").get_to(a.ip);
    j.at("collection").get_to(a.collection);
    j.at("state").get_to(a.state);
}

struct StGetTemperatureReq {
    std::string ip;
    int w;
    int h;
    int x0;
    int y0;
    int x1;
    int y1;
};

void from_json(const nlohmann::json &j, StGetTemperatureReq &a) {
    j.at("ip").get_to(a.ip);
    j.at("w").get_to(a.w);
    j.at("h").get_to(a.h);
    j.at("x0").get_to(a.x0);
    j.at("y0").get_to(a.y0);
    // j.at("x1").get_to(a.x1);
    // j.at("y1").get_to(a.y1);

    a.x1 = j.value("x1", 0);
    a.y1 = j.value("y1", 0);
}

struct StGetTemperatureXyRes {
    StBaseRes base;
    float temperature;
};

void to_json(nlohmann::json &j, const StGetTemperatureXyRes &a) {
    j = nlohmann::json{
        {"base", a.base},
        {"temperature", a.temperature},
    };
}

struct StGetTemperatureRectRes {
    StBaseRes base;
    float min_temperature;
    float max_temperature;
};

void to_json(nlohmann::json &j, const StGetTemperatureRectRes &a) {
    j = nlohmann::json{
        {"base", a.base},
        {"min_temperature", a.min_temperature},
        {"max_temperature", a.max_temperature},
    };
}

struct StGetNodesStatusRes {
    StBaseRes base;
    std::vector<stDevStatus> status;
};

void to_json(nlohmann::json &j, const StGetNodesStatusRes &a) {
    j = nlohmann::json{
        {"base", a.base},
        {"status", a.status},
    };
}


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
DevCollectionMaster *master_create() {
    return reinterpret_cast<DevCollectionMaster *>(new DH::DhMaster());
}

void master_destroy(DevCollectionMaster *master_handle) {
    if (master_handle) {
        delete reinterpret_cast<DH::DhMaster *>(master_handle);
    }
}

bool check_param(DevCollectionMaster *master_handle, char *req_str, char *buf, int buf_size, StBaseRes &st_res) {
    // 参数检查
    if (!master_handle || !req_str || !buf || buf_size <= 0) {
        st_res.state = 0;
        st_res.msg = "参数错误";
        return false;
    }

    return true;
}

int init_node(DevCollectionMaster *master_handle, char *req_str, char *buf, int buf_size) {
    StBaseRes st_res;

    // 参数检查
    if (!check_param(master_handle, req_str, buf, buf_size, st_res)) {
        nlohmann::json res = st_res;
        std::string res_str = res.dump();
        return for_res(res_str, buf, buf_size);
    }

    try {
        std::string req(req_str);
        nlohmann::json j = nlohmann::json::parse(req);
        StDevInfo st_dev_info = j;
        auto ret = reinterpret_cast<DH::DhMaster *>(master_handle)->init_node(st_dev_info);
        st_res.state = ret ? 1 : 0;
    } catch (std::exception &e) {
        st_res.state = 0;
        st_res.msg = e.what();
    }

    st_res.ts = get_unix_milliseconds();
    nlohmann::json res = st_res;
    std::string res_str = res.dump();

    return for_res(res_str, buf, buf_size);
}

int set_node_collection_state(DevCollectionMaster *master_handle, char *req_str, char *buf, int buf_size) {
    StBaseRes st_res;
    st_res.ts = get_unix_milliseconds();

    // 参数检查
    if (!check_param(master_handle, req_str, buf, buf_size, st_res)) {
        nlohmann::json res = st_res;
        std::string res_str = res.dump();
        return for_res(res_str, buf, buf_size);
    }

    try {
        std::string req(req_str);
        nlohmann::json j = nlohmann::json::parse(req);
        StSetNodeCollectionStateReq st_set_node_collection_state_req = j;
        auto &collection_name = st_set_node_collection_state_req.collection;
        if (collection_name.empty() || (collection_name != "hot" && collection_name != "frame")) {
            st_res.state = 0;
            st_res.msg = "参数错误，必须为 frame 或 hot";
            nlohmann::json res = st_res;
            std::string res_str = res.dump();
            return for_res(res_str, buf, buf_size);
        }

        auto &ip = st_set_node_collection_state_req.ip;
        auto &state = st_set_node_collection_state_req.state;
        bool ret = false;
        if (collection_name == "frame") {
            ret = reinterpret_cast<DH::DhMaster *>(master_handle)->set_node_frame_state(ip, state);
        } else {
            ret = reinterpret_cast<DH::DhMaster *>(master_handle)->set_node_hot_map_state(ip, state);
        }
        st_res.state = ret ? 1 : 0;
    } catch (std::exception &e) {
        st_res.state = 0;
        st_res.msg = e.what();
    }

    nlohmann::json res = st_res;
    std::string res_str = res.dump();

    return for_res(res_str, buf, buf_size);
}


int get_node_temperature_xy(DevCollectionMaster *master_handle, char *req_str, char *buf, int buf_size) {
    StBaseRes st_res;
    st_res.ts = get_unix_milliseconds();
    StGetTemperatureXyRes st_get_temperature_xy_res;

    // 参数检查
    if (!check_param(master_handle, req_str, buf, buf_size, st_res)) {
        st_get_temperature_xy_res.base = st_res;
        nlohmann::json res = st_get_temperature_xy_res;
        std::string res_str = res.dump();
        return for_res(res_str, buf, buf_size);
    }

    try {
        std::string req(req_str);
        nlohmann::json j = nlohmann::json::parse(req);
        StGetTemperatureReq st_get_temperature_req = j;

        auto &ip = st_get_temperature_req.ip;
        auto &w = st_get_temperature_req.w;
        auto &h = st_get_temperature_req.h;
        auto &x0 = st_get_temperature_req.x0;
        auto &y0 = st_get_temperature_req.y0;
        bool ret = false;
        float temperature = ZEROTEMPERATURE;

        ret = reinterpret_cast<DH::DhMaster *>(master_handle)->get_temperature_xy(ip, w, h, x0, y0, &temperature);
        st_res.state = ret ? 1 : 0;

        st_get_temperature_xy_res.temperature = temperature;
        st_get_temperature_xy_res.base = st_res;
    } catch (std::exception &e) {
        st_res.state = 0;
        st_res.msg = e.what();
        st_get_temperature_xy_res.base = st_res;
    }

    nlohmann::json res = st_get_temperature_xy_res;
    std::string res_str = res.dump();

    return for_res(res_str, buf, buf_size);
}

int get_node_temperature_rect(DevCollectionMaster *master_handle, char *req_str, char *buf, int buf_size) {
    StBaseRes st_res;
    st_res.ts = get_unix_milliseconds();
    StGetTemperatureRectRes st_get_temperature_rect_res;
    st_get_temperature_rect_res.min_temperature = ZEROTEMPERATURE;
    st_get_temperature_rect_res.max_temperature = ZEROTEMPERATURE;

    // 参数检查
    if (!check_param(master_handle, req_str, buf, buf_size, st_res)) {
        st_get_temperature_rect_res.base = st_res;
        nlohmann::json res = st_get_temperature_rect_res;
        std::string res_str = res.dump();
        return for_res(res_str, buf, buf_size);
    }

    try {
        std::string req(req_str);
        nlohmann::json j = nlohmann::json::parse(req);
        StGetTemperatureReq st_get_temperature_req = j;

        auto &ip = st_get_temperature_req.ip;
        auto &w = st_get_temperature_req.w;
        auto &h = st_get_temperature_req.h;
        auto &x0 = st_get_temperature_req.x0;
        auto &y0 = st_get_temperature_req.y0;
        auto &x1 = st_get_temperature_req.x1;
        auto &y1 = st_get_temperature_req.y1;
        bool ret = false;

        std::vector<float> temps = {ZEROTEMPERATURE, ZEROTEMPERATURE};

        ret = reinterpret_cast<DH::DhMaster *>(master_handle)->get_temperature_rect(ip, w, h, x0, y0, x1, y1, temps);
        st_res.state = ret ? 1 : 0;

        st_get_temperature_rect_res.min_temperature = temps.at(0);
        st_get_temperature_rect_res.max_temperature = temps.at(1);
        st_get_temperature_rect_res.base = st_res;
    } catch (std::exception &e) {
        st_res.state = 0;
        st_res.msg = e.what();
        st_get_temperature_rect_res.base = st_res;
    }

    nlohmann::json res = st_get_temperature_rect_res;
    std::string res_str = res.dump();

    return for_res(res_str, buf, buf_size);
}

int get_nodes_status(DevCollectionMaster *master_handle, char *buf, int buf_size) {
    StBaseRes st_res;
    st_res.ts = get_unix_milliseconds();
    StGetNodesStatusRes st_get_nodes_status_res;

    try {
        auto &vec = reinterpret_cast<DH::DhMaster *>(master_handle)->get_nodes_state();
        st_res.state = 1;
        st_get_nodes_status_res.base = st_res;

        std::vector<stDevStatus> vec_status;
        for (auto &it: vec) {
            auto &status = it.second;
            vec_status.emplace_back(status);
        }
        st_get_nodes_status_res.status = vec_status;
    } catch (std::exception &e) {
        st_res.state = 0;
        st_res.msg = e.what();
        std::vector<stDevStatus> vec_status;
        st_get_nodes_status_res.base = st_res;
        st_get_nodes_status_res.status = vec_status;
    }

    nlohmann::json res = st_get_nodes_status_res;
    std::string res_str = res.dump();

    return for_res(res_str, buf, buf_size);
}
}
