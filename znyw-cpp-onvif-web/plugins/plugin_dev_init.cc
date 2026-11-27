//
// Created by qxx on 2026/3/16.
//


#include "plugin_dev_init.h"
#include "plugin_onvif.h"

void plugin_dev_init::initAndStart(const Json::Value &config) {
    db_client = drogon::app().getDbClient("oceanbase_db");

    // 检查 sql 参数
    if (config.isNull() || !config.isObject()) {
        LOG_ERROR << "sql config is null";
        return;
    }

    if (!config.isMember("sql_for_all_dev")) {
        LOG_ERROR << "sql config is null";
        return;
    }

    sql_for_all_dev = config["sql_for_all_dev"].asString();
    // 单设备加载 SQL 可选，用于运行时按设备码重载
    if (config.isMember("sql_for_one_dev")) {
        sql_for_one_dev = config["sql_for_one_dev"].asString();
    }

    reload_from_db();
}

std::vector<std::string> plugin_dev_init::reload_from_db(const std::string &device_code_path) {
    std::vector<std::string> new_registered;

    if (!device_code_path.empty() && sql_for_one_dev.empty()) {
        LOG_ERROR << "sql_for_one_dev not configured, cannot reload single device";
        return new_registered;
    }

    // 1. 从 DB 读取设备（全量或单台）
    try {
        auto db_res = device_code_path.empty()
                          ? db_client->execSqlSync(sql_for_all_dev)
                          : db_client->execSqlSync(sql_for_one_dev, device_code_path);

        LOG_INFO << "Onvif Nodes load from DB: " << db_res.size();
        std::unique_lock<std::shared_mutex> lk(m_map_dev_info_mtx);
        for (auto &row: db_res) {
            auto ip = row["ip"].as<std::string>();
            auto uname = row["uname"].as<std::string>();
            auto passwd = row["passwd"].as<std::string>();
            auto channel_no = row["channel_no"].as<int>();
            std::string node_key = ip + ":" + std::to_string(channel_no);

            auto it = map_dev_info.find(node_key);
            if (it != map_dev_info.end()) {
                // 已存在节点保留注册标记，仅更新连接信息
                it->second.ip = ip;
                it->second.uname = uname;
                it->second.passwd = passwd;
                it->second.channel_no = channel_no;
                continue;
            }

            stDevInfoFromDb dev_info_from_db;
            dev_info_from_db.node_key = node_key;
            dev_info_from_db.ip = ip;
            dev_info_from_db.uname = uname;
            dev_info_from_db.passwd = passwd;
            dev_info_from_db.channel_no = channel_no;
            dev_info_from_db.is_registered = false;

            map_dev_info.insert_or_assign(node_key, std::move(dev_info_from_db));
        }

    } catch (std::exception &e) {
        LOG_ERROR << "Onvif load device from DB fail: " << e.what();
        return new_registered;
    }

    // 2. 注册尚未注册的节点（init_node 为异步初始化，设备离线也会登记并由后台线程重连）
    std::vector<std::string> pending_keys;
    {
        std::shared_lock<std::shared_mutex> lk(m_map_dev_info_mtx);
        for (const auto &it: map_dev_info) {
            if (!it.second.is_registered) {
                pending_keys.emplace_back(it.first);
            }
        }
    }

    for (const auto &node_key: pending_keys) {
        try {
            if (t_plugin_init_node(node_key)) {
                new_registered.emplace_back(node_key);
            }
        } catch (const std::exception &e) {
            LOG_ERROR << "init " << node_key << " exception: " << e.what();
        } catch (...) {
            LOG_ERROR << "init " << node_key << " unknown exception";
        }
    }

    return new_registered;
}

void plugin_dev_init::shutdown() {
}

bool plugin_dev_init::t_plugin_init_node(const std::string & node_key) {
    stDevInfoFromDb node_info_from_db;

    {   // 带锁操作
        std::shared_lock<std::shared_mutex> lk(m_map_dev_info_mtx);
        auto it = map_dev_info.find(node_key);
        if (it == map_dev_info.end()) {
            LOG_INFO << "Onvif Node: [" << node_key << "] not exist.";
            return false;
        }

        if (it->second.is_registered) {
            LOG_INFO << "Onvif Node [" << node_key << "] already registered.";
            return true;
        }

        node_info_from_db = it->second;
    }

    // 锁外操作
    try {
        auto ret = drogon::app().getPlugin<plugin_onvif>()->onvif_manage_ptr->init_node(
            node_info_from_db.ip, node_info_from_db.uname, node_info_from_db.passwd, node_info_from_db.channel_no
        );

        {   // 如论如何，在 web 端都注册成功， onvif 后端去做重联动作
            std::unique_lock<std::shared_mutex> lk(m_map_dev_info_mtx);
            if (const auto it = map_dev_info.find(node_key); it != map_dev_info.end()) {
                it->second.is_registered = true;
                LOG_INFO << "Onvif Node: [" << node_key << "] registered.";
            }
        }
        // 旧实现无论成功与否都返回 false，修正为真实结果
        return true;
    } catch (std::exception &e) {
        LOG_ERROR << "Onvif Node: [" << node_key << "] onvif init failed";
    }

    return false;
}