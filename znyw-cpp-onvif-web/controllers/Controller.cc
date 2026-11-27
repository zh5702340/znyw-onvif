#include "Controller.h"
#include "plugin_onvif.h"
#include "plugin_dev_init.h"
#include "item.h"

std::string req_search_key = "node";

void err_response(const std::function<void(const HttpResponsePtr &)> &callback) {
    Json::Value errorResp;
    errorResp["data"] = "";
    errorResp["state"] = 0;
    errorResp["st"] = get_unix_seconds();
    errorResp["msg"] = "Bad Request: Invalid JSON or Err JSON Key";
    auto errorHttpResponse = HttpResponse::newHttpJsonResponse(errorResp);
    errorHttpResponse->setStatusCode(k400BadRequest); // 设置状态码为 400
    callback(errorHttpResponse);
}

void return_response(const nlohmann::json &response, const std::function<void(const HttpResponsePtr &)> &callback) {
    Json::Value res;
    nlohmann2jsoncpp(response, res);
    const auto resp = HttpResponse::newHttpJsonResponse(res);
    callback(resp);
}

void web_ptz_action(const HttpRequestPtr &req, int act_id,
                    const std::function<void(const HttpResponsePtr &)> &callback) {

    const auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) {
        return err_response(callback);
    };

    //参数检查（字段缺失或类型错误都拒绝，旧逻辑 && 会漏掉类型错误的情况）
    if (!jsonPtr->isMember(req_search_key) || !(*jsonPtr)[req_search_key].isString()) return err_response(callback);

    auto node_key = (*jsonPtr)[req_search_key].asString();

    float p = 0, t = 0, z = 0, f = 0;
    if (act_id == 10) { // goto
        if (!jsonPtr->isMember("p") || !(*jsonPtr)["p"].isNumeric()) return err_response(callback);
        if (!jsonPtr->isMember("t") || !(*jsonPtr)["t"].isNumeric()) return err_response(callback);
        if (!jsonPtr->isMember("z") || !(*jsonPtr)["z"].isNumeric()) return err_response(callback);
        if (!jsonPtr->isMember("f") || !(*jsonPtr)["f"].isNumeric()) return err_response(callback);

        p = (*jsonPtr)["p"].asFloat();
        t = (*jsonPtr)["t"].asFloat();
        z = (*jsonPtr)["z"].asFloat();
        f = (*jsonPtr)["f"].asFloat();
    }

    // 进线程池：响应在任务执行完后按真实结果返回
    // 旧实现先异步投递任务，随后立即用空结果返回"成功"，属于假成功；
    // 且 callback 被 move 后又在外层使用，存在二次响应/悬空调用风险
    try {
        onvifActionTaskQueue->runTaskInQueue(
            [callback, node_key, act_id, p, t, z, f]() mutable {
                std::string ret_str;
                try {
                    ret_str = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->node_cam_action_controller(
                        node_key, act_id, p, t, z, f);
                } catch (std::exception &e) {
                    ret_str = std::string("ptz 操作异常: ") + e.what();
                }

                if (ret_str.empty()) {
                    ApiResponse<std::string> response{get_unix_seconds(), 1, "", ""};
                    const nlohmann::json nlohmann_response = response;
                    return_response(nlohmann_response, callback);
                } else {
                    // 失败时返回真实原因（如 ip not register : node）
                    ApiResponse<std::string> response{get_unix_seconds(), 0, ret_str + " : " + node_key, ""};
                    const nlohmann::json nlohmann_response = response;
                    return_response(nlohmann_response, callback);
                }
            });
    } catch (const std::exception &e) {
        ApiResponse<std::string> response{get_unix_seconds(), 0, node_key + ": ptz 操作失败", ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    }
}

void web_speed_action(const HttpRequestPtr &req, const std::function<void(const HttpResponsePtr &)> &callback) {
    const auto jsonPtr = req->getJsonObject();

    if (!jsonPtr) {
        err_response(callback);
        return;
    };

    //参数检查
    if (!jsonPtr->isMember(req_search_key) || !(*jsonPtr)[req_search_key].isString()) {
        err_response(callback);
        return;
    }
    if (!jsonPtr->isMember("opt") || !(*jsonPtr)["opt"].isInt()) {
        err_response(callback);
        return;
    }
    // 请求后端
    auto node_key = (*jsonPtr)[req_search_key].asString();

    auto opt = (*jsonPtr)["opt"].asInt();

    auto ret_int = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->node_pt_speed_set(
        node_key,
        opt);

    // 返回
    if (ret_int == 0) {
        std::string msg = "ip not register or device not supported : " + node_key;
        ApiResponse<std::string> response{get_unix_seconds(), 0, msg, ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    } else {
        ApiResponse<int> response{get_unix_seconds(), 1, "", ret_int};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    }
}

void Controller::node_state(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    const auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) return err_response(callback);

    //参数检查
    if (!jsonPtr->isMember(req_search_key) || !(*jsonPtr)[req_search_key].isString()) { return err_response(callback); }
    // 请求后端
    auto node_key = (*jsonPtr)[req_search_key].asString();

    // 走线程池
    onvifActionTaskQueue->runTaskInQueue(
        [callback = std::move(callback),
            node_key
            ]() mutable {

            try {
                auto ret_str = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->node_get_rt_state(node_key);

                if (ret_str == "ip not register") {
                    ApiResponse<std::string> response{get_unix_seconds(), 0, ret_str + " : " + node_key, ""};
                    const nlohmann::json nlohmann_response = response;
                    return_response(nlohmann_response, callback);
                    return;
                }
                runtimePTZstate state;
                auto node_json = nlohmann::json::parse(ret_str);

                try {
                    state = node_json;
                } catch (const std::exception &e) {
                    LOG_ERROR << e.what();
                    LOG_ERROR << "node: " << node_key << " : " << ret_str;
                    state.P = node_json.contains("P") && !node_json["P"].is_null() ? node_json["P"].get<float>() : 0.0f;
                    state.T = node_json.contains("T") && !node_json["T"].is_null() ? node_json["T"].get<float>() : 0.0f;
                    state.Z = node_json.contains("Z") && !node_json["Z"].is_null() ? node_json["Z"].get<float>() : 0.0f;
                    state.F = node_json.contains("F") && !node_json["F"].is_null() ? node_json["F"].get<float>() : 0.0f;
                    state.is_idle = node_json.contains("is_idle") && !node_json["is_idle"].is_null() ? node_json["is_idle"].get<bool>() : false;
                    state.is_ptz = node_json.contains("is_ptz") && !node_json["is_ptz"].is_null() ? node_json["is_ptz"].get<bool>() : false;
                    state.state = node_json.contains("state") && !node_json["state"].is_null() ? node_json["state"].get<int>() : 0;
                    state.relogin_times = node_json.contains("relogin_times") && !node_json["relogin_times"].is_null() ? node_json["relogin_times"].get<uint64_t>() : 0ULL;
                }

                ApiResponse<runtimePTZstate> response{get_unix_seconds(), 1, "", state};
                const nlohmann::json nlohmann_response = response;
                return_response(nlohmann_response, callback);
            } catch (const std::exception &e) {
                LOG_ERROR << e.what();
                LOG_ERROR << "node: " << node_key << " : ";
                runtimePTZstate state;
                ApiResponse<runtimePTZstate> response{get_unix_seconds(), 0, "get node state error", state};
                const nlohmann::json nlohmann_response = response;
                return_response(nlohmann_response, callback);
            }
        }
    );
}

void Controller::state_of_all_nodes(const HttpRequestPtr &req,
                                    std::function<void(const HttpResponsePtr &)> &&callback) {
    // LOG_INFO << "state_of_all_nodes start! ";
    std::string ret_str;
    try {
        ret_str = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->get_state_of_all_nodes();
        // LOG_INFO << "state_of_all_nodes res: " << ret_str.size();
    } catch (const std::exception &e) {
        // printf("!!!! - %s\n", e.what());
        ApiResponse<std::string> response{get_unix_seconds(), 0, e.what(), ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
        return;
    }

    // 返回
    nlohmann::json j_data;
    try {
        j_data = nlohmann::json::parse(ret_str);
    } catch (const std::exception &e) {
        // printf("Failed to parse JSON: %s, ret_str: %s\n", e.what(), ret_str.c_str());
        std::string err_str = "Json parse failed, str is : " + ret_str;

        LOG_ERROR << e.what();
        LOG_ERROR << err_str;

        ApiResponse<std::string> response{get_unix_seconds(), 0, err_str, ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
        return;
    }

    // std::map<std::string, runtimePTZstate> map_nodes_state = j_data.get<std::map<std::string, runtimePTZstate> >();

    // 遍历 res json
    std::map<std::string, runtimePTZstate> map_nodes_state;
    for (auto& [node_key, node_json] : j_data.items()) {
        runtimePTZstate state;

        try {
            state = node_json;
            map_nodes_state[node_key] = state;
        } catch (const std::exception &e) {
            LOG_ERROR << e.what();
            LOG_ERROR << "node: " << node_key << " : " << node_json.dump();
            // 手动解析每个字段，对 null 使用默认值
            // printf("\tinfo parse fail : node: %s: %s\n", node_key.c_str(), node_json.dump().c_str());
            state.P = node_json.contains("P") && !node_json["P"].is_null() ? node_json["P"].get<float>() : 0.0f;
            state.T = node_json.contains("T") && !node_json["T"].is_null() ? node_json["T"].get<float>() : 0.0f;
            state.Z = node_json.contains("Z") && !node_json["Z"].is_null() ? node_json["Z"].get<float>() : 0.0f;
            state.F = node_json.contains("F") && !node_json["F"].is_null() ? node_json["F"].get<float>() : 0.0f;
            state.is_idle = node_json.contains("is_idle") && !node_json["is_idle"].is_null() ? node_json["is_idle"].get<bool>() : false;
            state.is_ptz = node_json.contains("is_ptz") && !node_json["is_ptz"].is_null() ? node_json["is_ptz"].get<bool>() : false;
            state.state = node_json.contains("state") && !node_json["state"].is_null() ? node_json["state"].get<int>() : 0;
            state.relogin_times = node_json.contains("relogin_times") && !node_json["relogin_times"].is_null() ? node_json["relogin_times"].get<uint64_t>() : 0ULL;
            map_nodes_state[node_key] = state;
        }
    }

    ApiResponse<std::map<std::string, runtimePTZstate> > response{get_unix_seconds(), 1, "", map_nodes_state};
    const nlohmann::json nlohmann_response = response;
    return_response(nlohmann_response, callback);
}

void Controller::node_info(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    const auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) return err_response(callback);

    //参数检查
    if (!jsonPtr->isMember(req_search_key) || !(*jsonPtr)[req_search_key].isString()) { return err_response(callback); }
    // 请求后端
    auto node_key = (*jsonPtr)[req_search_key].asString();

    auto ret_str = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->node_get_onvif_info(node_key);

    // 返回
    if (ret_str == "ip not register") {
        ApiResponse<std::string> response{get_unix_seconds(), 0, ret_str + " : " + node_key, ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    } else {
        nlohmann::json j_data = nlohmann::json::parse(ret_str);
        onvifInfo onvif_info = j_data;
        deviceInfo device_info = onvif_info.device_info;

        ApiResponse<deviceInfo> response{get_unix_seconds(), 1, "", device_info};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    }
}

void Controller::snapshoturi(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    const auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) return err_response(callback);

    //参数检查
    if (!jsonPtr->isMember(req_search_key) || !(*jsonPtr)[req_search_key].isString()) { return err_response(callback); }
    // 请求后端
    auto node_key = (*jsonPtr)[req_search_key].asString();
    auto ret_str = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->node_capture_frame(node_key);

    // 返回
    if (ret_str == "ip not register") {
        ApiResponse<std::string> response{get_unix_seconds(), 0, ret_str + " : " + node_key, ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    } else {
        nlohmann::json j;
        j["uri"] = ret_str;
        ApiResponse<nlohmann::json> response{get_unix_seconds(), 1, "", j};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    }
}

void Controller::node_goto(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 10, callback);
}

void Controller::zero(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 4, callback);
}

void Controller::left(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 3, callback);
}

void Controller::right(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 5, callback);
}

void Controller::up(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 1, callback);
}

void Controller::down(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 7, callback);
}

void Controller::zoom_up(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 2, callback);
}

void Controller::zoom_down(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 0, callback);
}

void Controller::ptz_stop(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 12, callback);
}

void Controller::focus_up(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 8, callback);
}

void Controller::focus_down(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 6, callback);
}

void Controller::focus_stop(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 13, callback);
}

void Controller::iris_up(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 16, callback);
}

void Controller::iris_down(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_ptz_action(req, 15, callback);
}

void Controller::speed_info(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    web_speed_action(req, callback);
}

void Controller::register_node(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    const auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) return err_response(callback);

    // 必填 ip/uname/passwd，channel_no 缺省为 1
    if (!jsonPtr->isMember("ip") || !(*jsonPtr)["ip"].isString() || (*jsonPtr)["ip"].asString().empty() ||
        !jsonPtr->isMember("uname") || !(*jsonPtr)["uname"].isString() ||
        !jsonPtr->isMember("passwd") || !(*jsonPtr)["passwd"].isString()) {
        return err_response(callback);
    }

    auto ip = (*jsonPtr)["ip"].asString();
    auto uname = (*jsonPtr)["uname"].asString();
    auto passwd = (*jsonPtr)["passwd"].asString();
    int channel_no = (jsonPtr->isMember("channel_no") && (*jsonPtr)["channel_no"].isInt())
                         ? (*jsonPtr)["channel_no"].asInt() : 1;
    const std::string node_key = ip + ":" + std::to_string(channel_no);

    try {
        // init_node 为异步初始化：设备离线也会登记，由后台线程持续重连
        const bool ok = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->init_node(
            ip, uname, passwd, channel_no);

        if (ok) {
            ApiResponse<std::string> response{get_unix_seconds(), 1, "", node_key};
            const nlohmann::json nlohmann_response = response;
            return_response(nlohmann_response, callback);
        } else {
            ApiResponse<std::string> response{get_unix_seconds(), 0, "register failed : " + node_key, ""};
            const nlohmann::json nlohmann_response = response;
            return_response(nlohmann_response, callback);
        }
    } catch (const std::exception &e) {
        ApiResponse<std::string> response{get_unix_seconds(), 0, "register error : " + node_key, ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    }
}

void Controller::reload_nodes(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    // 可选 device_code_path：指定则只重载该设备（sql_for_one_dev），否则全量重载
    std::string device_code_path;
    const auto jsonPtr = req->getJsonObject();
    if (jsonPtr && jsonPtr->isMember("device_code_path") && (*jsonPtr)["device_code_path"].isString()) {
        device_code_path = (*jsonPtr)["device_code_path"].asString();
    }

    try {
        auto new_nodes = drogon::app().getPlugin<plugin_dev_init>()->reload_from_db(device_code_path);
        ApiResponse<std::vector<std::string>> response{get_unix_seconds(), 1, "", new_nodes};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    } catch (const std::exception &e) {
        ApiResponse<std::string> response{get_unix_seconds(), 0, e.what(), ""};
        const nlohmann::json nlohmann_response = response;
        return_response(nlohmann_response, callback);
    }
}

void Controller::check_alive(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback) {
    ApiResponse<int> response{get_unix_seconds(), 1, "", 200};
    const nlohmann::json nlohmann_response = response;
    return_response(nlohmann_response, callback);
}
