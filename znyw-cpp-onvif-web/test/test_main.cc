#include <iostream>
#include <string>

#include "onvif/onvif_struct.h"

int main(int argc, char** argv) 
{
    std::string str = R"({"F":0.0,"P":1.0,"T":null,"Z":0.03125,"is_idle":true,"is_ptz":true,"relogin_times":0,"state":1})";

    nlohmann::json node_json = nlohmann::json::parse(str);

    auto t = node_json.contains("T") && !node_json["T"].is_null() ? node_json["T"].get<float>() : 0.0f;

    std::cout << t << std::endl;
}
