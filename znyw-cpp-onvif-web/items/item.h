//
// Created by qxx on 2026/3/15.
//

#ifndef CPP_ONVIF_WEB_ITEM_H
#define CPP_ONVIF_WEB_ITEM_H

#pragma once

#include <json.hpp>

inline uint64_t get_unix_seconds() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

template<typename T>
struct ApiResponse {
    uint64_t st{};
    int state{};
    std::string msg;
    T data;

    friend void to_json(nlohmann::json& j, const ApiResponse& response) {
        j = nlohmann::json{
            {"st", response.st},
            {"state", response.state},
            {"msg", response.msg},
            {"data", response.data},
        };
    }
};

inline void nlohmann2jsoncpp(const nlohmann::json &nj, Json::Value &jv) {
    std::string jsonString = nj.dump();
    Json::CharReaderBuilder charBuilder;
    const std::unique_ptr<Json::CharReader> reader(charBuilder.newCharReader());
    JSONCPP_STRING err;
    bool ok = reader->parse(jsonString.data(),
                            jsonString.data() + jsonString.size(),
                            &jv,
                            &err);
    if (!ok) {
        throw std::runtime_error("Failed to convert nlohmann::json to Json::Value: " + err);
    }
}

inline void nlohmannstr2jsoncpp(const std::string &jsonString, Json::Value &jv) {
    Json::CharReaderBuilder charBuilder;
    const std::unique_ptr<Json::CharReader> reader(charBuilder.newCharReader());
    JSONCPP_STRING err;
    bool ok = reader->parse(jsonString.data(),
                            jsonString.data() + jsonString.size(),
                            &jv,
                            &err);
    if (!ok) {
        throw std::runtime_error("Failed to convert nlohmann::json to Json::Value: " + err);
    }
}

#endif //CPP_ONVIF_WEB_ITEM_H