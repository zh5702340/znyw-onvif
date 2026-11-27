#pragma once

#include <drogon/HttpController.h>

using namespace drogon;

extern std::string req_search_key;


class Controller : public drogon::HttpController<Controller> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(Controller::node_state, "/center/camera/state", Post);
        ADD_METHOD_TO(Controller::state_of_all_nodes, "/center/camera/state_of_all_nodes", Post);
        ADD_METHOD_TO(Controller::node_info, "/center/camera/node_info", Post);
        ADD_METHOD_TO(Controller::snapshoturi, "/center/camera/snapshoturi", Post);
        ADD_METHOD_TO(Controller::node_goto, "/center/camera/goto", Post);
        ADD_METHOD_TO(Controller::zero, "/center/camera/zero", Post);
        ADD_METHOD_TO(Controller::left, "/center/camera/left", Post);
        ADD_METHOD_TO(Controller::right, "/center/camera/right", Post);
        ADD_METHOD_TO(Controller::up, "/center/camera/up", Post);
        ADD_METHOD_TO(Controller::down, "/center/camera/down", Post);
        ADD_METHOD_TO(Controller::zoom_up, "/center/camera/zoom_up", Post);
        ADD_METHOD_TO(Controller::zoom_down, "/center/camera/zoom_down", Post);
        ADD_METHOD_TO(Controller::ptz_stop, "/center/camera/ptz_stop", Post);
        ADD_METHOD_TO(Controller::focus_up, "/center/camera/focus_up", Post);
        ADD_METHOD_TO(Controller::focus_down, "/center/camera/focus_down", Post);
        ADD_METHOD_TO(Controller::focus_stop, "/center/camera/focus_stop", Post);
        ADD_METHOD_TO(Controller::iris_up, "/center/camera/iris_up", Post);
        ADD_METHOD_TO(Controller::iris_down, "/center/camera/iris_down", Post);
        ADD_METHOD_TO(Controller::speed_info, "/center/camera/speed_info", Post);
        ADD_METHOD_TO(Controller::register_node, "/center/camera/register", Post);
        ADD_METHOD_TO(Controller::reload_nodes, "/center/camera/reload", Post);
        ADD_METHOD_TO(Controller::check_alive, "/center/camera/check_alive", Get);
    METHOD_LIST_END

    static void node_state(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void state_of_all_nodes(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void node_info(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void snapshoturi(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void node_goto(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void zero(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void left(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void right(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void up(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void down(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void zoom_up(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void zoom_down(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void ptz_stop(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void focus_up(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void focus_down(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void focus_stop(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void iris_up(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void iris_down(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    // static void speed_up(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    // static void speed_down(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void speed_info(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void register_node(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void reload_nodes(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);

    static void check_alive(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);


};
