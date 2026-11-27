#include <drogon/drogon.h>
#include <plugins/plugin_onvif.h>
#include <filesystem>
#include <cstdio>

int main() {
    // LOG_INFO << "Onvif Server Start!!";

    // std::cout.setf(std::ios::unitbuf);
    // std::cerr.setf(std::ios::unitbuf);

    setvbuf(stdout, nullptr, _IONBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);

    std::string config_file;

    if (std::filesystem::exists("../config.json")) config_file = "../config.json";
    else config_file = "./config.json";


    drogon::app().loadConfigFile(config_file);

    // 新增线程池
    onvifActionTaskQueue =
    std::make_unique<trantor::ConcurrentTaskQueue>(
    32, "onvifActionTaskQueue");

    drogon::app().run();

    onvifActionTaskQueue->stop();
    onvifActionTaskQueue.reset();

    return 0;
}
