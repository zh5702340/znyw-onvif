//
// Created by qxx on 2026/3/16.
//

#ifndef CPP_ONVIF_CONTROLLER_ONVIF_STRUCT_H
#define CPP_ONVIF_CONTROLLER_ONVIF_STRUCT_H

#pragma once
#include "json.hpp"

struct stWebState {

};

struct deviceInfo {
    std::string HardwareId;
    std::string Model;
    std::string Manufacturer;
    std::string SerialNumber;
    std::string FirmwareVersion;
};

inline void to_json(nlohmann::json &j, const deviceInfo &a) {
    j = nlohmann::json{
        {"HardwareId", a.HardwareId},
        {"Model", a.Model},
        {"Manufacturer", a.Manufacturer},
        {"SerialNumber", a.SerialNumber},
        {"FirmwareVersion", a.FirmwareVersion},
    };
}

inline void from_json(const nlohmann::json &j, deviceInfo &a) {
    j.at("HardwareId").get_to(a.HardwareId);
    j.at("Model").get_to(a.Model);
    j.at("Manufacturer").get_to(a.Manufacturer);
    j.at("SerialNumber").get_to(a.SerialNumber);
    j.at("FirmwareVersion").get_to(a.FirmwareVersion);
}

struct streamInfo {
    std::string rtsp_uri;
    std::string snapshot_uri; // 不为空，则说明是无超时的固定抓图地址；为空，则每次通过接口取地址
};

inline void to_json(nlohmann::json &j, const streamInfo &a) {
    j = nlohmann::json{
        {"rtsp_uri", a.rtsp_uri},
        {"snapshot_uri", a.snapshot_uri},
    };
}

inline void from_json(const nlohmann::json &j, streamInfo &a) {
    j.at("rtsp_uri").get_to(a.rtsp_uri);
    j.at("snapshot_uri").get_to(a.snapshot_uri);
}

struct onvifInfo {
    deviceInfo device_info;
    streamInfo stream_info;
    std::string last_error;
};

inline void to_json(nlohmann::json &j, const onvifInfo &a) {
    j = nlohmann::json{
        {"device_info", a.device_info},
        {"stream_info", a.stream_info},
        {"last_error", a.last_error},
    };
}

inline void from_json(const nlohmann::json &j, onvifInfo &a) {
    j.at("device_info").get_to(a.device_info);
    j.at("stream_info").get_to(a.stream_info);
    j.at("last_error").get_to(a.last_error);
}

struct runtimePTZstate {
    float P = 0;
    float T = 0;
    float Z = 0;
    float F = 0;
    bool is_idle = false; // -1: 未知； 0: 闲； 1: 忙
    bool is_ptz = false;
    int state = 0; // -4: 账号密码错误；-3: 超时，可能是网络问题，也可能是设备刚刚离线; -2: 主机离线；-1：设备离线；0: 连接中; 1: 在线; 2: 通道号不存在;
    uint64_t relogin_times = 0;
};

inline void to_json(nlohmann::json &j, const runtimePTZstate &a) {
    j = nlohmann::json{
        {"P", std::round(a.P * 1000000.0) / 1000000.0},
        {"T", std::round(a.T * 1000000.0) / 1000000.0},
        {"Z", std::round(a.Z * 1000000.0) / 1000000.0},
        {"F", std::round(a.F * 1000000.0) / 1000000.0},
        {"is_idle", a.is_idle},
        {"is_ptz", a.is_ptz},
        {"state", a.state},
        {"relogin_times", a.relogin_times},

    };
}

inline void from_json(const nlohmann::json &j, runtimePTZstate &a) {
    j.at("P").get_to(a.P);
    j.at("T").get_to(a.T);
    j.at("Z").get_to(a.Z);
    j.at("F").get_to(a.F);
    j.at("is_idle").get_to(a.is_idle);
    j.at("is_ptz").get_to(a.is_ptz);
    j.at("state").get_to(a.state);
    j.at("relogin_times").get_to(a.relogin_times);

}

#endif //CPP_ONVIF_CONTROLLER_ONVIF_STRUCT_H
