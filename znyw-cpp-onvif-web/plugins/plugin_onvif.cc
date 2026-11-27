//
// Created by qxx on 2026/3/14.
//

#include <plugins/plugin_onvif.h>

std::unique_ptr<trantor::ConcurrentTaskQueue> onvifActionTaskQueue;

void plugin_onvif::initAndStart(const Json::Value &config) {
    onvif_manage_ptr = std::make_unique<OnViF::WebOnvifController>();
}

void plugin_onvif::shutdown() {
    onvif_manage_ptr->set_quit();
}

