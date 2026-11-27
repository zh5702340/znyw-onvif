//
// Created by qxx on 2025/12/15.
//

#ifndef ONVIF_CONTROLLER_H
#define ONVIF_CONTROLLER_H

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <utility>

#include "httpda.h"
#include "soapPTZBindingProxy.h"
#include "soapMediaBindingProxy.h"
#include "soapDeviceBindingProxy.h"
#include "soapImagingBindingProxy.h"
#include "json.hpp"
#include <regex>
#include <shared_mutex>

#include "onvif_struct.h"

namespace OnViF {
    class OnvifController {
    public:
        std::shared_mutex g_state_mtx;
        std::shared_mutex g_proxy_device_mtx;
        std::shared_mutex g_proxy_media_mtx;
        std::shared_mutex g_proxy_ptz_mtx;
        std::shared_mutex g_proxy_ptz_state_mtx;
        std::shared_mutex g_proxy_imaging_mtx;
        std::shared_mutex g_proxy_imaging_state_mtx;
        std::shared_mutex g_proxy_speed_mtx;

        OnvifController(std::string ip, std::string uname, std::string passwd,
                        const int channel_no = 1) : m_ip(std::move(ip)), m_username(std::move(uname)),
                                                    m_password(std::move(passwd)), m_channel_no(channel_no) {
            // 初始化放到后台线程执行，避免设备离线时构造函数（注册接口）长时间阻塞
            m_check_thread = std::thread([this]() {
                try {
                    init();
                } catch (const std::exception &e) {
                    printf("onvif init error: %s:%d : %s\n", m_ip.c_str(), m_channel_no, e.what());
                }
                backend_check_state();
            });
        };

        ~OnvifController() {
            is_quit.store(true, std::memory_order_release);
            m_cv.notify_all();

            // 等待线程真正退出
            if (m_check_thread.joinable()) {
                try {
                    m_check_thread.join();
                } catch (const std::exception &e) {
                    printf("join check thread failed: %s", e.what()) ;
                }
            }

            proxy_device.destroy();
            proxy_imaging.destroy();
            proxy_imaging_state.destroy();
            proxy_ptz.destroy();
            proxy_ptz_state.destroy();
            proxy_media.destroy();
        };
        OnvifController(const OnvifController &) = delete;
        OnvifController &operator=(const OnvifController &) = delete;

        void init_soap();
        void init();

        bool runtime_status();
        bool runtime_status_new();

        /*
         *  act id
         *  0: zoom down;    1: up;          2: zoom up;
         *  3: left;        4: goto zero;   5: right;
         *  6: focus down;   7: down;        8: focus up;
         *  9: goto anywhere;
         *  10: goto angwhere with focus;
         *  11: focus absolute;
         *  12: stop ptz;
         *  13: stop focus;
         *  14: set zero
         *  15: iris down
         *  16: iris up
         */
        bool cam_action_controller(int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);

        std::string capture_frame();

        std::string get_last_error();

        std::string get_onvif_info();

        std::string get_rt_state();

        // PT 速度调整
        // 0: -; 1: +;
        // 返回 1 ~ 8 速度档位
        int pt_speed_set(int opt = 0);

        void set_quit();

        bool is_show = false;
        onvifInfo onvif_info{};
        runtimePTZstate runtime_ptz_state{};

    protected:
        void backend_check_state();

        void set_rt_state(float p, float t, float z, float f, float is_idle, int state, int times);

        bool init_device_service();

        bool get_device_info(bool relogin = false);

        bool get_services_uri();

        void get_cam_datetime(int t = 0);

        bool init_media_service();

        bool init_ptz_service();

        bool init_imaging_service();

        std::string init_snapshot_uri();

        void err_action(const std::string &prefix_str, soap *soap, int ret);

        bool dahua_get_channel_stream(std::string &rtsp_uri) const;

        bool hikvision_get_channel_stream(std::string &rtsp_uri) const;

    protected: // PTZ && FOCUS && IRIS && SPEED
        bool ptz_absolute_move(float p, float t, float z);

        bool ptz_continue_move(int act_id);

        bool ptz_stop();

        bool imaging_focus_continue_move(int act_id);

        bool imaging_focus_absolute_move(float f);

        bool imaging_focus_stop();

        bool imaging_switch_focus_mode(int mod = 0);

        bool imaging_iris_operation(int opt = 1);

        bool ptz_imaging_absolute_move(float p, float t, float z, float f);

    protected:
        bool ptz_set_zero();

        bool ptz_goto_zero();

        struct http_da_info device_da_info{};
        struct http_da_info ptz_da_info{};
        struct http_da_info ptz_status_da_info{};
        struct http_da_info imaging_da_info{};
        struct http_da_info imaging_status_da_info{};
        struct http_da_info media_da_info{};

        // digest 认证方式下，统一的调用
        template<typename ProxyType, typename ReqType, typename RespType>
        int digest_auth_call(
            ProxyType &proxy,
            http_da_info &proxy_da_info,
            int (ProxyType::*method)(ReqType *, RespType &),
            ReqType *req,
            RespType &resp) {

            /*
            大华
            proxy_da_info.userid: admin
            proxy_da_info.passwd: xxxxxxx
            proxy_da_info.nonce: XJlVOEX5i/ie69w9kSMJ2D3IOG32N6B6HFiqI6Vp3ZW_BKbeyTiDmhP_BktG0WCK
            proxy_da_info.authrealm: Login to 96db6cab28b6a71c09db6f202aa0b5ba
            proxy_da_info.opaque:
            proxy_da_info.qop: auth
            proxy_da_info.alg: MD5

            海康
            proxy_da_info.userid: admin
            proxy_da_info.passwd: xxxxxx
            proxy_da_info.nonce: 326564363a34393861306133333ae33ba7046d9d58791e185a24d8581ef3
            proxy_da_info.authrealm: IP Camera(FU723)
            proxy_da_info.qop: auth

            大华的 nonce 是随机数，每次请求都会改变，也就导致每次都要 401 挑战，也就是 2 次请求
            海康是固定值，所以只需要一次 401 挑战就可复用
             */

            http_da_restore(proxy.soap, &proxy_da_info);
            // 此时 soap 的 userid 和 passwd 是 正常的
            int result = (proxy.*method)(req, resp);
            // 此时 soap 的 userid 和 passwd 是 null

            // if (proxy_da_info.userid) std::cerr << "proxy_da_info.userid: " << proxy_da_info.userid << std::endl;
            // if (proxy_da_info.passwd) std::cerr << "proxy_da_info.passwd: " << proxy_da_info.passwd << std::endl;
            // if (proxy_da_info.nonce) std::cerr << "start proxy_da_info.nonce: " << proxy_da_info.nonce << std::endl;
            // if (proxy_da_info.authrealm) std::cerr << "proxy_da_info.authrealm: " << proxy_da_info.authrealm << std::endl;
            // if (proxy_da_info.opaque) std::cerr << "proxy_da_info.opaque: " << proxy_da_info.opaque << std::endl;
            // if (proxy_da_info.qop) std::cerr << "proxy_da_info.qop: " << proxy_da_info.qop << std::endl;
            // if (proxy_da_info.alg) std::cerr << "proxy_da_info.alg: " << proxy_da_info.alg << std::endl;

            if (result == 401) {
                // 此时 soap 中的 authrealm 字段保存了服务器的验证文本
                http_da_save(proxy.soap, &proxy_da_info,
                             proxy.soap->authrealm,
                             m_username.c_str(),        // 手动加上账号
                             m_password.c_str()
                );
                result = (proxy.*method)(req, resp);
                // std::cerr << "401认证" << std::endl;
                // 此时 soap 的 userid 和 passwd 是 null
                // proxy.soap->userid = m_username.c_str();
                // proxy.soap->passwd = m_password.c_str();
                // if (proxy_da_info.nonce) std::cerr << "end proxy_da_info.nonce: " << proxy_da_info.nonce << std::endl;

            }
            return result;
        }

    private:
        constexpr static float ptzfst_val = -1000;


        // 大华的任何设备，都能获取到 http://www.onvif.org/ver20/ptz/wsd
        // 也能从能力集中确定有 PTZ
        // 所以无法判断是否真的有 ptz 功能
        // 因此，当初始化 ptz service 时，执行一次获取 ptz 状态的动作
        // 来确定是否真的有 ptz 能力
        bool is_real_has_ptz = false;
        bool is_real_has_imaging = true;
        constexpr static int check_time = 60;

        std::string m_ip;
        std::string m_username;
        std::string m_password;
        int m_channel_no = 1;
        int changjia = 0;   // 0: 大华；1: 大华NVR； 2:海康； 3:海康NVR

        std::string m_device_service_url;
        char m_device_service_url_buf[256]{};
        std::string m_media_service_url_v10;
        char m_media_service_url_v10_buf[256]{};
        std::string m_media_service_url_v20;
        char m_media_service_url_v20_buf[256]{};
        std::string m_ptz_service_url;
        char m_ptz_service_url_buf[256]{};
        std::string m_imaging_service_url;
        char m_imaging_service_url_buf[256]{};

        // 超时时间
        constexpr static int connect_timeout = 10;
        constexpr static int recv_timeout = 10;
        constexpr static int send_timeout = 10;

        DeviceBindingProxy proxy_device;
        MediaBindingProxy proxy_media;
        PTZBindingProxy proxy_ptz;
        ImagingBindingProxy proxy_imaging;
        PTZBindingProxy proxy_ptz_state;
        ImagingBindingProxy proxy_imaging_state;

        std::string profile_token; // 从 media 获取
        std::string vedio_token; // 从 media 获取
        std::string m_rtsp_url;
        std::string m_snapshot_url;

        std::string ptz_abs_pt_space;
        std::string ptz_abs_z_space;
        std::string ptz_continue_pt_space;
        std::string ptz_continue_z_space;

        std::string error_string;

        // pt 的移动速度范围是 0 ~ 1.0
        // 分为 8 份，每次速度调整，以 1/8 = 0.125 为基础
        float pt_speed = 0.5;
        float pt_speed_change = 0.125;

        // 线程保护
        std::atomic<bool> is_quit{false};
        std::atomic<bool> is_init_soap{false};
        std::mutex m_cv_mtx;
        std::condition_variable m_cv;
        std::thread m_check_thread;
    };


    class MasterOnvifController {
    public:
        MasterOnvifController();

        ~MasterOnvifController();

    public:
        bool init_node(std::string &ip, std::string &uname, std::string &passwd, int channel_no = 1);

        std::string node_capture_frame(std::string &ip);

        std::string node_get_last_error(std::string &ip);

        std::string node_get_onvif_info(std::string &ip);

        std::string node_get_rt_state(std::string &ip);

        std::string get_state_of_all_nodes();

        void t_fetch_nodes_state();

        // PT 速度调整
        // 0: -; 1: +;
        // 返回 1 ~ 8 速度档位
        int node_pt_speed_set(std::string &ip, int opt = 0);

        bool node_cam_action_controller(std::string &ip, int act_id, float p = 0.0, float t = 0.0, float z = 0.0,
                                        float f = 0.0);

    private:
        std::shared_mutex g_state_mtx;
        std::map<std::string, std::unique_ptr<OnvifController> > map_onvif_node;
        std::map<std::string, runtimePTZstate> map_onvif_state_of_all_nodes;


    };
}

#endif //ONVIF_CONTROLLER_H
