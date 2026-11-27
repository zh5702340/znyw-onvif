//
// Created by qxx on 2026/3/16.
//

#ifndef CPP_ONVIF_WEB_PLUGIN_DEV_INIT_H
#define CPP_ONVIF_WEB_PLUGIN_DEV_INIT_H

#pragma once

#include <shared_mutex>
#include <drogon/plugins/Plugin.h>
#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>

struct stDevInfoFromDb {
    std::string node_key;
    std::string ip;
    std::string uname;
    std::string passwd;
    int channel_no;
    bool is_registered = false;
};

using namespace drogon;

class plugin_dev_init : public drogon::Plugin<plugin_dev_init> {
public:
    plugin_dev_init() = default;

    ~plugin_dev_init() override = default;

    void initAndStart(const Json::Value &config) override;

    void shutdown() override;

    bool t_plugin_init_node(const std::string &node_key);

    /**
     * 运行时从 DB 重新加载并注册设备，无需重启进程
     * @param device_code_path 为空则全量加载；否则仅加载该设备（使用 sql_for_one_dev）
     * @return 本次新注册的节点 key 列表
     */
    std::vector<std::string> reload_from_db(const std::string &device_code_path = "");

private:
    mutable std::shared_mutex m_map_dev_info_mtx;
    std::map<std::string, stDevInfoFromDb> map_dev_info;

    orm::DbClientPtr db_client;

    std::string sql_for_all_dev;
    std::string sql_for_one_dev;
};


#endif //CPP_ONVIF_WEB_PLUGIN_DEV_INIT_H
