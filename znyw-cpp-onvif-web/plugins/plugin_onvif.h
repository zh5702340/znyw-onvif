//
// Created by qxx on 2026/3/14.
//

#ifndef CPP_ONVIF_WEB_PLUGIN_H
#define CPP_ONVIF_WEB_PLUGIN_H

#pragma once
#include <drogon/drogon.h>
#include <drogon/plugins/Plugin.h>
#include <string>
#include <onvif/onvif_web.h>

using namespace drogon;

#include <trantor/utils/ConcurrentTaskQueue.h>

// 全局线程池
extern std::unique_ptr<trantor::ConcurrentTaskQueue> onvifActionTaskQueue;

class plugin_onvif : public drogon::Plugin<plugin_onvif> {
    public:
    plugin_onvif() = default;
    ~plugin_onvif() override = default;

    void initAndStart(const Json::Value &config) override;
    void shutdown() override;

    std::unique_ptr<OnViF::WebOnvifController> onvif_manage_ptr;
};


#endif //CPP_ONVIF_WEB_PLUGIN_H
