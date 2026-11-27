//
// Created by qxx on 2025/12/15.
//

#include "onvif_controller.h"

#include <thread>

#include "wsseapi.h"

namespace OnViF {

    void OnvifController::init_soap() {
        if (is_init_soap.load(std::memory_order_acquire)) return;

        try {
            {
            std::lock_guard<std::shared_mutex> g_proxy_device_mtx_lock(g_proxy_device_mtx);
            proxy_device.soap->connect_timeout = connect_timeout;
            proxy_device.soap->recv_timeout = recv_timeout;
            proxy_device.soap->send_timeout = send_timeout;
            soap_register_plugin(proxy_device.soap, http_da);
            http_da_save(proxy_device.soap, &device_da_info, device_da_info.authrealm, m_username.c_str(),
                         m_password.c_str());
        }

        {
            std::lock_guard<std::shared_mutex> g_proxy_media_mtx_lock(g_proxy_media_mtx);
            proxy_media.soap->connect_timeout = connect_timeout;
            proxy_media.soap->recv_timeout = recv_timeout;
            proxy_media.soap->send_timeout = send_timeout;

            soap_set_imode(proxy_media.soap, SOAP_XML_IGNORENS);
            soap_register_plugin(proxy_media.soap, http_da);
            http_da_save(proxy_media.soap, &media_da_info, media_da_info.authrealm, m_username.c_str(),
                         m_password.c_str());
        }

        {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);
            proxy_ptz.soap->connect_timeout = connect_timeout;
            proxy_ptz.soap->recv_timeout = recv_timeout;
            proxy_ptz.soap->send_timeout = send_timeout;
            soap_register_plugin(proxy_ptz.soap, http_da);
            http_da_save(proxy_ptz.soap, &ptz_da_info, ptz_da_info.authrealm, m_username.c_str(), m_password.c_str());
        }

        {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_state_mtx_lock(g_proxy_ptz_state_mtx);
            proxy_ptz_state.soap->connect_timeout = connect_timeout;
            proxy_ptz_state.soap->recv_timeout = recv_timeout;
            proxy_ptz_state.soap->send_timeout = send_timeout;
            soap_register_plugin(proxy_ptz_state.soap, http_da);
            http_da_save(proxy_ptz_state.soap, &ptz_status_da_info, ptz_status_da_info.authrealm, m_username.c_str(),
                         m_password.c_str());
        }
        {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);
            proxy_imaging.soap->connect_timeout = connect_timeout;
            proxy_imaging.soap->recv_timeout = recv_timeout;
            proxy_imaging.soap->send_timeout = send_timeout;
            soap_register_plugin(proxy_imaging.soap, http_da);
            http_da_save(proxy_imaging.soap, &imaging_da_info, imaging_da_info.authrealm, m_username.c_str(),
                         m_password.c_str());
        }

        {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_state_mtx_lock(g_proxy_imaging_state_mtx);
            proxy_imaging_state.soap->connect_timeout = connect_timeout;
            proxy_imaging_state.soap->recv_timeout = recv_timeout;
            proxy_imaging_state.soap->send_timeout = send_timeout;
            soap_register_plugin(proxy_imaging_state.soap, http_da);
            http_da_save(proxy_imaging_state.soap, &imaging_status_da_info, imaging_status_da_info.authrealm,
                         m_username.c_str(), m_password.c_str());
        }

        is_init_soap.store(std::memory_order_release);

        } catch (std::exception &e) {
            printf("%s:%d init soap err: %s\n", m_ip.c_str(), m_channel_no, e.what());
        }
    }

    void OnvifController::init() {
        init_soap();

        {
            std::lock_guard<std::shared_mutex> g_proxy_device_mtx_lock(g_proxy_device_mtx);
            sprintf(m_device_service_url_buf, "http://%s/onvif/device_service", m_ip.c_str());
            proxy_device.soap_endpoint = m_device_service_url_buf;

        } {
            std::lock_guard<std::shared_mutex> g_proxy_media_mtx_lock(g_proxy_media_mtx);
            sprintf(m_media_service_url_v10_buf, "http://%s/onvif/media_service", m_ip.c_str());
            sprintf(m_media_service_url_v20_buf, "http://%s/onvif/media_service", m_ip.c_str());
            proxy_media.soap_endpoint = m_media_service_url_v10_buf;

        } {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);
            sprintf(m_ptz_service_url_buf, "http://%s/onvif/ptz_service", m_ip.c_str());
            proxy_ptz.soap_endpoint = m_ptz_service_url_buf;


        } {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_state_mtx_lock(g_proxy_ptz_state_mtx);
            proxy_ptz_state.soap_endpoint = m_ptz_service_url_buf;

        } {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);
            sprintf(m_imaging_service_url_buf, "http://%s/onvif/imaging_service", m_ip.c_str());
            proxy_imaging.soap_endpoint = m_imaging_service_url_buf;

        } {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_state_mtx_lock(g_proxy_imaging_state_mtx);
            proxy_imaging_state.soap_endpoint = m_imaging_service_url_buf;
        }

        if (!init_device_service()) {
            // set_rt_state(ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, 1, 0);
            // runtime_status();
        } else {
            set_rt_state(ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, 1, 0);
            runtime_status();
        }
    }

    void OnvifController::backend_check_state() {
        while (!is_quit.load(std::memory_order_acquire)) {
            {
                std::unique_lock<std::mutex> lk(m_cv_mtx);
                m_cv.wait_for(lk, std::chrono::seconds(check_time),
                              [this] { return is_quit.load(std::memory_order_acquire); });
            }
            if (is_quit.load(std::memory_order_acquire)) break;

            try {
                // 当为 0 时，上次 login 已经过了 1 分钟
                int runtime_ptz_state_state; {
                    std::lock_guard<std::shared_mutex> g_proxy_ptz_state_mtx_lock(g_proxy_ptz_state_mtx);
                    runtime_ptz_state_state = runtime_ptz_state.state;
                }

                if (runtime_ptz_state_state == -4) {
                    // 账号密码错误，不做操作
                } else if (runtime_ptz_state_state < 1) {
                    // 其他无法登录的情况
                    set_rt_state(ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, 1);
                    init();
                } else {
                    // 登录成功
                    // get_cam_datetime(1);
                    runtime_status();
                }
            } catch (std::exception &e) {
                printf("node(err): %s:%d : %s\n", m_ip.c_str(), m_channel_no, e.what());
            }
        }
    }

    void OnvifController::set_rt_state(const float p, const float t, const float z, const float f, const float is_idle,
                                       const int state, const int times) {
        std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
        if (p != ptzfst_val) runtime_ptz_state.P = p;
        if (t != ptzfst_val) runtime_ptz_state.T = t;
        if (z != ptzfst_val) runtime_ptz_state.Z = z;
        if (f != ptzfst_val) runtime_ptz_state.F = f;
        if (is_idle != ptzfst_val) {
            if (is_idle == 0 || is_idle == 1) runtime_ptz_state.is_idle = static_cast<bool>(is_idle);
        }
        if (state != static_cast<int>(ptzfst_val)) runtime_ptz_state.state = state;
        if (times != static_cast<int>(ptzfst_val)) {
            if (times == 1) runtime_ptz_state.relogin_times += times;
            else runtime_ptz_state.relogin_times = times;
        }
    }

    std::string OnvifController::get_rt_state() {
        runtime_status();
        nlohmann::json j = runtime_ptz_state;

        return j.dump();
    }

    bool OnvifController::init_device_service() {
        if (!get_device_info()) return false;

        if (!get_services_uri()) return false;

        if (!init_media_service()) return false;

        if (!init_ptz_service()) return false;

        onvif_info.stream_info.rtsp_uri = m_rtsp_url;

        if (!init_imaging_service()) return false;

        return true;
    }

    bool OnvifController::get_device_info(bool relogin) {
        _tds__GetDeviceInformation req;
        _tds__GetDeviceInformationResponse res;

        int ret = 99; {
            std::lock_guard<std::shared_mutex> g_proxy_device_mtx_lock(g_proxy_device_mtx);
            ret = digest_auth_call(proxy_device, device_da_info,
                                   &DeviceBindingProxy::GetDeviceInformation, &req, res);
        }

        if (is_show && !relogin)
            printf("- 获取 device info -\n");

        if (ret == SOAP_OK) {
            if (is_show && !relogin) {
                printf("\tHardware ID  : %s\n", res.HardwareId.c_str());
                printf("\tModel        : %s\n", res.Model.c_str());
                printf("\tManufacturer : %s\n", res.Manufacturer.c_str());
                printf("\tFirmware     : %s\n", res.FirmwareVersion.c_str());
                printf("\tSerial       : %s\n", res.SerialNumber.c_str());
            }

            onvif_info.device_info.HardwareId = res.HardwareId;
            onvif_info.device_info.Model = res.Model;
            onvif_info.device_info.Manufacturer = res.Manufacturer;
            onvif_info.device_info.FirmwareVersion = res.FirmwareVersion;
            onvif_info.device_info.SerialNumber = res.SerialNumber;

            // 厂商转大写，后面判断厂商用
            std::transform(onvif_info.device_info.Manufacturer.begin(), onvif_info.device_info.Manufacturer.end(),
                           onvif_info.device_info.Manufacturer.begin(), ::toupper);

        } else {
            // 失败
            {
                std::lock_guard<std::shared_mutex> g_proxy_device_mtx_lock(g_proxy_device_mtx);
                err_action("获取 device info 失败", proxy_device.soap, ret);
            }
            return false;
        }
        return true;
    }

    bool OnvifController::get_services_uri() {
        _tds__GetServices req;
        req.IncludeCapability = false; // 通常不需要能力详情
        _tds__GetServicesResponse res;

        if (is_show)
            printf("- 获取 services uri -\n");

        int ret = 99; {
            std::lock_guard<std::shared_mutex> g_proxy_device_mtx_lock(g_proxy_device_mtx);
            ret = digest_auth_call(proxy_device, device_da_info,
                                   &DeviceBindingProxy::GetServices, &req, res);
            if (ret != SOAP_OK) {
                err_action("获取 service uri 失败", proxy_device.soap, ret);
                return false;
            }
        }

        for (const auto &service: res.Service) {
            if (service && !service->Namespace.empty() && !service->XAddr.empty()) {
                std::string ns = service->Namespace;
                std::string addr = service->XAddr;

                if (is_show) {
                    printf("\t ns: %s - uri: %s\n", ns.c_str(), addr.c_str());
                }

                // printf("\tip: %s - ns: %s - uri: %s\n", m_ip.c_str(), ns.c_str(), addr.c_str());

                if (ns == "http://www.onvif.org/ver20/ptz/wsdl") {
                    m_ptz_service_url = addr;
                    snprintf(m_ptz_service_url_buf, sizeof(m_ptz_service_url_buf), "%s",addr.c_str());
                } else if (ns == "http://www.onvif.org/ver20/media/wsdl") {
                    // 当前使用的是 media2,如果是media，则为 http://www.onvif.org/ver10/media/wsdl
                    m_media_service_url_v20 = addr;
                    snprintf(m_media_service_url_v20_buf, sizeof(m_media_service_url_v20), "%s",addr.c_str());
                } else if (ns == "http://www.onvif.org/ver10/media/wsdl") {
                    m_media_service_url_v10 = addr;
                    snprintf(m_media_service_url_v10_buf, sizeof(m_media_service_url_v10), "%s",addr.c_str());
                } else if (ns == "http://www.onvif.org/ver20/imaging/wsdl") {
                    m_imaging_service_url = addr;
                    snprintf(m_imaging_service_url_buf, sizeof(m_imaging_service_url), "%s",addr.c_str());
                }
            }
        }

        // std::cout << m_ip << " - " << m_media_service_url_v10 << " - " << m_media_service_url_v20 << " - " << m_ptz_service_url << std::endl;

        return true;
    }

    void OnvifController::get_cam_datetime(int t) {
        std::string errstr = "状态(系统时间)检查失败" + std::to_string(t);
        _tds__GetSystemDateAndTime req_datetime;
        _tds__GetSystemDateAndTimeResponse response_datetime;

        int ret = 99; {
            std::lock_guard<std::shared_mutex> g_proxy_device_mtx_lock(g_proxy_device_mtx);
            ret = digest_auth_call(proxy_device, device_da_info, &DeviceBindingProxy::GetSystemDateAndTime,
                                   &req_datetime, response_datetime);

            if (ret != SOAP_OK) {
                err_action(errstr, proxy_device.soap, ret);
            }
        }
    }

    bool OnvifController::init_media_service() {
        bool is_match_chnnel = false;

        // 获取 token
        if (is_show)
            printf("- 获取 media profiles\n");

        int ret = 99;
        _trt__GetProfiles profile_req;
        _trt__GetProfilesResponse profile_res; {
            std::lock_guard<std::shared_mutex> g_proxy_media_mtx_lock(g_proxy_media_mtx);
            if (m_media_service_url_v10.empty()) {
                proxy_media.soap_endpoint = m_media_service_url_v20.c_str();
            } else {
                proxy_media.soap_endpoint = m_media_service_url_v10.c_str();
            }
            ret = digest_auth_call(proxy_media, media_da_info,
                                   &MediaBindingProxy::GetProfiles, &profile_req, profile_res);
            // 现场有大华球机，型号一样固件一样完全一样，但是有的能走 v20 有的只能走 v10
            if (ret != SOAP_OK) {
                // m_media_service_url_v10 失败后改为 m_media_service_url_v20

                std::cerr << "m_media_service_url_v10 fail!!: " << m_media_service_url_v10 << std::endl;

                proxy_media.soap_endpoint = m_media_service_url_v20.c_str();
                ret = digest_auth_call(proxy_media, media_da_info,
                                   &MediaBindingProxy::GetProfiles, &profile_req, profile_res);
                if (ret != SOAP_OK) {
                    std::cerr << "m_media_service_url_v20 fail!!: " << m_media_service_url_v20 << std::endl;
                    err_action("获取 media profile 失败", proxy_media.soap, ret);
                    return false;
                }
            }
        }

        _trt__GetVideoSources video_req;  // 或 Media2 对应的结构体
        _trt__GetVideoSourcesResponse video_res;  // 存放返回结果
        {
            std::lock_guard<std::shared_mutex> g_proxy_media_mtx_lock(g_proxy_media_mtx);
            ret = digest_auth_call(proxy_media, media_da_info,
                                   &MediaBindingProxy::GetVideoSources, &video_req, video_res);
            if (ret != SOAP_OK) {
                    err_action("获取 media video source 失败", proxy_media.soap, ret);
                    return false;
            }

            if (!video_res.VideoSources.empty()) {
                // 注意：你需要根据实际情况匹配正确的通道
                printf("获取 media video source 成功\n");

                for (int i = 0; i < video_res.VideoSources.size(); i++) {
                    if (!video_res.VideoSources[i]) continue;
                    auto &video_source_token = video_res.VideoSources[i]->token;
                    printf("\t v_token: %s\n", video_source_token.c_str());
                }
            }
        }

        // 正常情况
        profile_token.clear();
        vedio_token.clear();

        // 判断设备类型
        if (onvif_info.device_info.Manufacturer.find("DAHUA") != std::string::npos) {
            changjia = 0;
        } else if (onvif_info.device_info.Manufacturer.find("HIKVISION") != std::string::npos) {
            changjia = 2;
        }

        for (int i = 0; i < profile_res.Profiles.size(); i++) {
            auto &profile = profile_res.Profiles[i];
            if (!profile || !profile->VideoSourceConfiguration) continue;

            auto &_video_token = profile->VideoSourceConfiguration->SourceToken;
            // 不带云台的设备可能没有 PTZConfiguration，后续使用前需判空
            auto *ptz_cfg = profile->PTZConfiguration;

            // 获取 rtsp
            std::string chanel_stream_uri;
            _trt__GetStreamUri stream_req;
            _trt__GetStreamUriResponse stream_res;

            tt__StreamSetup stream_setup;
            stream_setup.Stream = tt__StreamType::RTP_Unicast;
            tt__Transport transport;
            transport.Protocol = tt__TransportProtocol::RTSP;
            stream_setup.Transport = &transport;
            stream_req.ProfileToken = profile->token;
            stream_req.StreamSetup = &stream_setup; {
                std::lock_guard<std::shared_mutex> g_proxy_media_mtx_lock(g_proxy_media_mtx);
                ret = digest_auth_call(proxy_media, media_da_info,
                                       &MediaBindingProxy::GetStreamUri, &stream_req, stream_res);
                if (ret != SOAP_OK) {
                    err_action("获取 RTSP 失败", proxy_media.soap, ret);
                    return false;
                }
            }

            chanel_stream_uri = stream_res.MediaUri ? stream_res.MediaUri->Uri : "";
            if (chanel_stream_uri.empty()) continue;

            if (is_show) {
                printf(
                    // "\tname: [%s] - token: [%s] - [%s] - [%s] -\n\t\t[%s] - [%s] - [%s] - [%s]\n\t[%s]\n ",
                    "\tname: [%s] - token: [%s] - [%s] - [%s] -\n\t\t[%s]\n ",
                    profile->Name.c_str(),
                    profile->token.c_str(),
                    ptz_cfg ? ptz_cfg->token.c_str() : "",
                    _video_token.c_str(),
                    // _ptz_abs_pt_space->c_str(),
                    // _ptz_abs_z_space->c_str(),
                    // _ptz_continue_pt_space->c_str(),
                    // _ptz_continue_z_space->c_str(),
                    chanel_stream_uri.c_str()
                );
            }
            if (is_match_chnnel) continue;

            // 根据 rtsp 流的格式，来判断通道号和主码流; 不再区分分辨率
            // 大华： rtsp://192.168.0.109:554/cam/realmonitor?channel=1&subtype=0&unicast=true&proto=Onvif]
            // 大华 NVR：同摄像头
            // 海康： rtsp://192.168.0.113:554/Streaming/Channels/101?transportmode=unicast&profile=Profile_1]
            // 海康 NVR： rtsp://192.168.1.210:554/Streaming/Unicast/channels/702  7 是nvr的通道号，02 是内部什么的通道号

            if (changjia == 0 || changjia == 1) {
                is_match_chnnel = dahua_get_channel_stream(chanel_stream_uri);
            } else {
                changjia = 2;
                is_match_chnnel = hikvision_get_channel_stream(chanel_stream_uri);
            }

            // 海康NVR 需要重设 vedio_token 等参数
            if (onvif_info.device_info.Manufacturer.find("HIKVISION") != std::string::npos) {
                // 判断是否 NVR
                // Model        : DS-8616N-K8-V3
                // Model 按 - 切分的第二个，里面有字符 N 就是 NVR

                std::vector<std::string> tokens;
                std::string delimiter = "-";
                size_t start_pos = 0;
                size_t end_pos = onvif_info.device_info.Model.find(delimiter);

                while (end_pos != std::string::npos) {
                    tokens.emplace_back(onvif_info.device_info.Model.substr(start_pos, end_pos - start_pos));
                    start_pos = end_pos + 1;
                    end_pos = onvif_info.device_info.Model.find(delimiter, start_pos);
                }

                if (tokens.size() >= 2) {
                    if (tokens.at(1).find("N") != std::string::npos) {
                        // 是 NVR
                        changjia = 3;
                    }
                }
            }

            if (is_match_chnnel) {
                // printf("_video_token: %s\n", _video_token.c_str());
                if (changjia != 3) {
                    profile_token = profile->token;
                    vedio_token = _video_token;
                    if (ptz_cfg && ptz_cfg->DefaultAbsolutePantTiltPositionSpace)
                        ptz_abs_pt_space = *ptz_cfg->DefaultAbsolutePantTiltPositionSpace;
                    if (ptz_cfg && ptz_cfg->DefaultAbsoluteZoomPositionSpace)
                        ptz_abs_z_space = *ptz_cfg->DefaultAbsoluteZoomPositionSpace;
                    if (ptz_cfg && ptz_cfg->DefaultContinuousPanTiltVelocitySpace)
                        ptz_continue_pt_space = *ptz_cfg->DefaultContinuousPanTiltVelocitySpace;
                    if (ptz_cfg && ptz_cfg->DefaultContinuousZoomVelocitySpace)
                        ptz_continue_z_space = *ptz_cfg->DefaultContinuousZoomVelocitySpace;
                } else {
                    profile_token = profile->token;
                    vedio_token = _video_token;
                }

            }
        }

        if (!is_match_chnnel) {
            std::string errstr = "[" + m_ip + ":" + std::to_string(m_channel_no) +  "] " + "通道号: " + std::to_string(m_channel_no) + " 不存在";
            set_rt_state(ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, ptzfst_val, 2, 0);
            // runtime_ptz_state.state = 2;
            // printf("%s\n", errstr.c_str());
            std::cerr << errstr << std::endl;
            return false;
        }

        // 获取 RTSP
        if (is_show)
            printf("- 获取 rtsp uri -\n");

        _trt__GetStreamUri stream_req;
        _trt__GetStreamUriResponse stream_res;

        tt__StreamSetup stream_setup;
        stream_setup.Stream = tt__StreamType::RTP_Unicast;
        tt__Transport transport;
        transport.Protocol = tt__TransportProtocol::RTSP;
        stream_setup.Transport = &transport;

        stream_req.ProfileToken = profile_token;
        stream_req.StreamSetup = &stream_setup; {
            std::lock_guard<std::shared_mutex> g_proxy_media_mtx_lock(g_proxy_media_mtx);
            ret = digest_auth_call(proxy_media, media_da_info,
                                   &MediaBindingProxy::GetStreamUri, &stream_req, stream_res);
            if (ret != SOAP_OK) {
                err_action("获取 RTSP 失败", proxy_media.soap, ret);
                return false;
            }
        }

        if (!stream_res.MediaUri || stream_res.MediaUri->Uri.empty()) {
            std::string _error_string = "[" + m_ip + ":" + std::to_string(m_channel_no) +  "] " + "获取 RTSP 失败: uri 为空";
            printf("%s\n", _error_string.c_str());
            return false;
        }

        m_rtsp_url.clear();
        m_rtsp_url = stream_res.MediaUri->Uri;
        size_t pos = m_rtsp_url.find("://");
        if (pos != std::string::npos) {
            const std::string auth_part = m_username + ":" + m_password + "@";
            m_rtsp_url.insert(pos + 3, auth_part);
        }

        if (is_show)
            printf("\trtsp uri: %s\n", m_rtsp_url.c_str());

        // 设置 抓图 uri
        _trt__GetSnapshotUri get_snapshot_uri_req;

        get_snapshot_uri_req.ProfileToken = profile_token;
        auto snapshot_uri = init_snapshot_uri();
        if (is_show)
            printf("\tsnapshot uri: %s\n", snapshot_uri.c_str());

        return true;
    }

    bool OnvifController::init_ptz_service() {
        if (is_show)
            printf("- 初始化 ptz service -\n");

        // 判断是否真的支持 PTZ
        _tptz__GetStatus get_ptz_status_req;
        get_ptz_status_req.ProfileToken = profile_token;

        int ret = 99; {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_state_mtx_lock(g_proxy_ptz_state_mtx);
            _tptz__GetStatusResponse get_ptz_status_res;
            ret = digest_auth_call(proxy_ptz_state, ptz_status_da_info,
                                   &PTZBindingProxy::GetStatus, &get_ptz_status_req, get_ptz_status_res);

            if (ret != SOAP_OK) {
                err_action("确定设备不支持 PTZ", proxy_ptz_state.soap, ret);
                is_real_has_ptz = false;
                runtime_ptz_state.is_ptz = false;
            } else {
                is_real_has_ptz = true;
                runtime_ptz_state.is_ptz = true;
            }
        } {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);
            _tptz__Stop get_ptz_stop_req;
            get_ptz_stop_req.ProfileToken = profile_token;
            _tptz__StopResponse res;

            digest_auth_call(proxy_ptz, ptz_da_info,
                             &PTZBindingProxy::Stop, &get_ptz_stop_req, res);
        }

        return true;
    }

    bool OnvifController::init_imaging_service() {
        if (is_show)
            printf("- 初始化 imaging service -\n");

        _timg__StopResponse res_init;
        _timg__Stop get_imaging_stop_init;
        get_imaging_stop_init.VideoSourceToken = vedio_token;

        int ret = 99; {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);
            ret = digest_auth_call(proxy_imaging, imaging_da_info,
                                   &ImagingBindingProxy::Stop, &get_imaging_stop_init, res_init);

            if (ret != SOAP_OK) {
                err_action("imaging 初始化失败", proxy_imaging.soap, ret);
                is_real_has_imaging = false;
            }
        } {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_state_mtx_lock(g_proxy_imaging_state_mtx);
            _timg__GetStatusResponse getImgSettingsResp;
            _timg__GetStatus get_imaging_settings_req;
            get_imaging_settings_req.VideoSourceToken = vedio_token;

            ret = digest_auth_call(proxy_imaging_state, imaging_status_da_info,
                                   &ImagingBindingProxy::GetStatus, &get_imaging_settings_req, getImgSettingsResp);

            if (ret != SOAP_OK) {
                err_action("imaging status 初始化失败", proxy_imaging_state.soap, ret);
                is_real_has_imaging = false;
            }
        }
        return true;
    }

    std::string OnvifController::init_snapshot_uri() {
        std::string frame_uri;

        _trt__GetSnapshotUriResponse res;
        _trt__GetSnapshotUri get_snapshot_uri_req;
        get_snapshot_uri_req.ProfileToken = profile_token; {
            std::lock_guard<std::shared_mutex> g_proxy_media_mtx_lock(g_proxy_media_mtx);

            auto ret = digest_auth_call(proxy_media, media_da_info,
                                        &MediaBindingProxy::GetSnapshotUri, &get_snapshot_uri_req, res);

            if (ret != SOAP_OK) {
                err_action("获取抓图地址失败", proxy_media.soap, ret);
                return frame_uri;
            }
        }

        if (res.MediaUri && !res.MediaUri->Uri.empty()) {
            frame_uri = res.MediaUri->Uri;
            std::string https_str = "https://";
            size_t pos = frame_uri.find(https_str);
            if (pos != std::string::npos) {
                frame_uri.replace(pos, https_str.length(), "http://");
            }
        }

        if (res.MediaUri && !res.MediaUri->InvalidAfterConnect && !res.MediaUri->InvalidAfterReboot)
            onvif_info.stream_info.snapshot_uri = frame_uri;

        return frame_uri;
    }

    void OnvifController::err_action(const std::string &prefix_str, soap *soap, int ret) { {
            std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
            if (runtime_ptz_state.state == 2) return;
        }

        const char *fault_cstr = soap_fault_string(soap);

        std::string fault_str;

        if (fault_cstr == nullptr) {
            fault_str = "未知错误";
        } else {
            fault_str = std::string(fault_cstr);
        }

        std::string _error_string = prefix_str + ":(" + std::to_string(ret) + ") - [" + m_ip + "-" + std::to_string(
                                        m_channel_no) +
                                    "] - " + fault_str;

        // 用子串匹配代替精确相等，兼容不同 gSOAP 版本的错误文案；401 明确视为鉴权失败
        if (fault_str.find("Network is unreachable") != std::string::npos) {
            // 主机离线
            set_rt_state(0, 0, 0, 0, 0, -2, ptzfst_val);
        } else if (fault_str.find("No route to host") != std::string::npos ||
                   fault_str.find("Host not found") != std::string::npos) {
            // 设备离线
            set_rt_state(0, 0, 0, 0, 0, -1, ptzfst_val);
        } else if (fault_str.find("Connection refused") != std::string::npos) {
            // 设备离线后，重新连线中
            set_rt_state(0, 0, 0, 0, 0, 0, ptzfst_val);
        } else if (fault_str.find("Timeout") != std::string::npos) {
            // 超时，有可能是网络问题，也有可能是刚刚设备离线
            set_rt_state(0, 0, 0, 0, 0, -3, ptzfst_val);
        } else if (ret == 401 || fault_str.find("Not Authorized") != std::string::npos ||
                   fault_str.find("Unauthorized") != std::string::npos) {
            // 账号密码错
            set_rt_state(0, 0, 0, 0, 0, -4, ptzfst_val);
        }

        // 记录到成员，供 get_last_error 查询（旧实现只打印不保存，last_error 接口永远为空）
        error_string = _error_string;

        std::cerr << _error_string << std::endl;
        soap_print_fault_location(soap, stderr);
    }

    bool OnvifController::dahua_get_channel_stream(std::string &rtsp_uri) const {
        std::regex all_pattern("channel=(\\d+)&subtype=(\\d+)");
        std::smatch matches;
        if (std::regex_search(rtsp_uri, matches, all_pattern)) {
            auto _channel = std::stoi(matches[1].str());
            auto _stream = std::stoi(matches[2].str());

            if (_stream != 0) return false;
            if (_channel != m_channel_no) return false;
            return true;
        }
        return false;
    }

    bool OnvifController::hikvision_get_channel_stream(std::string &rtsp_uri) const {
        std::regex channel_pattern("[Cc]hannels/(\\d+)");
        std::smatch matches;

        if (!std::regex_search(rtsp_uri, matches, channel_pattern)) return false;

        // 海康通道编码：通道号 = 编号 / 100，码流 = 编号 % 100（1 主码流，2 子码流）
        // 如 IPC 的 101 表示通道 1 主码流；NVR 的 1001 表示通道 10 主码流
        // 旧实现只取第一位数字，通道号 >= 10 时必然误判
        const int id = std::stoi(matches[1].str());
        if (id < 100) return false;

        const int channel = id / 100;
        const int stream = id % 100;

        if (channel != m_channel_no) return false;

        // 海康 NVR 的 Streaming/Unicast/channels/702 格式中，末两位并非码流编号，放宽码流限制
        if (rtsp_uri.find("Unicast") != std::string::npos) return true;

        return stream == 1;
    }

    std::string OnvifController::get_last_error() {
        return error_string;
    }

    std::string OnvifController::get_onvif_info() {
        nlohmann::json j = onvif_info;
        return j.dump();
    }

    bool OnvifController::runtime_status_new() {
{
            std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
            if (!is_real_has_ptz && runtime_ptz_state.state == 1) {
                // 没有 ptz 功能的情况下，请求一次系统时间，来确定是否断线
                get_cam_datetime();
                return true;
            }

            if (runtime_ptz_state.state != 1) {
                if (runtime_ptz_state.state != -3)
                    return false;
            }
        }

        _tptz__GetStatus get_ptz_status_req;
        get_ptz_status_req.ProfileToken = profile_token;
        _tptz__GetStatusResponse get_ptz_status_res;

        int ret = 99; {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_state_mtx_lock(g_proxy_ptz_state_mtx);
            ret = digest_auth_call(proxy_ptz_state, ptz_status_da_info, &PTZBindingProxy::GetStatus,
                                   &get_ptz_status_req, get_ptz_status_res);

            if (ret != SOAP_OK) {
                err_action("获取 ptz status 失败", proxy_ptz_state.soap, ret);
                return false;
            }
        }

        if (!get_ptz_status_res.PTZStatus) {
            err_action("获取 ptz status 失败, PTZStatus 为空", proxy_ptz_state.soap, ret);
            return false;
        }

        auto &position = get_ptz_status_res.PTZStatus->Position;
        auto &moveStatus = get_ptz_status_res.PTZStatus->MoveStatus;

        // 部分固件会缺 Position/MoveStatus 子字段，统一空指针保护，缺字段时保留上次坐标
        const float pos_p = (position && position->PanTilt) ? position->PanTilt->x : ptzfst_val;
        const float pos_t = (position && position->PanTilt) ? position->PanTilt->y : ptzfst_val;
        const float pos_z = (position && position->Zoom) ? position->Zoom->x : ptzfst_val;

        bool is_ptz_idle = false;

        if (moveStatus && moveStatus->PanTilt && moveStatus->Zoom &&
            *moveStatus->PanTilt == tt__MoveStatus::IDLE && *moveStatus->Zoom == tt__MoveStatus::IDLE)
            is_ptz_idle = true;

        _timg__GetStatusResponse getImgSettingsResp;
        _timg__GetStatus get_imaging_settings_req;
        get_imaging_settings_req.VideoSourceToken = vedio_token; {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_state_mtx_lock(g_proxy_imaging_state_mtx);

            ret = digest_auth_call(proxy_imaging_state, imaging_status_da_info,
                                   &ImagingBindingProxy::GetStatus, &get_imaging_settings_req, getImgSettingsResp);

            if (ret != SOAP_OK) {
                err_action("获取 imaging status 失败", proxy_imaging_state.soap, ret);
                return false;
            }
        }

        bool is_focus_idle = false;

        if (!getImgSettingsResp.Status || !getImgSettingsResp.Status->FocusStatus20) {
            // 设备未返回聚焦状态，仅按 PTZ 判断空闲，聚焦坐标保留上次值
            const float ptz_only_idle = is_ptz_idle ? 1.0f : 0.0f;
            set_rt_state(pos_p, pos_t, pos_z, ptzfst_val, ptz_only_idle, ptzfst_val, ptzfst_val);
            return true;
        }

        auto &focus_positon = getImgSettingsResp.Status->FocusStatus20->Position;
        auto &focus_movestatus = getImgSettingsResp.Status->FocusStatus20->MoveStatus;

        // 大华 - focus 状态正常
        // 海康 - 运动时为 1，停止时为 UNKNOWN
        if (focus_movestatus == tt__MoveStatus::IDLE || focus_movestatus == tt__MoveStatus::UNKNOWN)
            is_focus_idle = true;

        float is_idle = 0;
        if (is_ptz_idle && is_focus_idle) is_idle = 1;
        else is_idle = 0;

        set_rt_state(pos_p, pos_t, pos_z, focus_positon, is_idle,
                     ptzfst_val, ptzfst_val);

        return true;
    }

    bool OnvifController::runtime_status() {
        {
            std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
            if (!is_real_has_ptz && runtime_ptz_state.state == 1) {
                // 没有 ptz 功能的情况下，请求一次系统时间，来确定是否断线
                get_cam_datetime();
                return true;
            }

            if (runtime_ptz_state.state != 1) {
                if (runtime_ptz_state.state != -3)
                    return false;
            }
        }

        _tptz__GetStatus get_ptz_status_req;
        get_ptz_status_req.ProfileToken = profile_token;
        _tptz__GetStatusResponse get_ptz_status_res;

        int ret = 99; {
            std::lock_guard<std::shared_mutex> g_proxy_ptz_state_mtx_lock(g_proxy_ptz_state_mtx);
            ret = digest_auth_call(proxy_ptz_state, ptz_status_da_info, &PTZBindingProxy::GetStatus,
                                   &get_ptz_status_req, get_ptz_status_res);

            if (ret != SOAP_OK) {
                err_action("获取 ptz status 失败", proxy_ptz_state.soap, ret);
                return false;
            }
        }

        if (!get_ptz_status_res.PTZStatus) {
            err_action("获取 ptz status 失败, PTZStatus 为空", proxy_ptz_state.soap, ret);
            return false;
        }

        auto &position = get_ptz_status_res.PTZStatus->Position;
        auto &moveStatus = get_ptz_status_res.PTZStatus->MoveStatus;

        // 部分固件会缺 Position/MoveStatus 子字段，统一空指针保护，缺字段时保留上次坐标
        const float pos_p = (position && position->PanTilt) ? position->PanTilt->x : ptzfst_val;
        const float pos_t = (position && position->PanTilt) ? position->PanTilt->y : ptzfst_val;
        const float pos_z = (position && position->Zoom) ? position->Zoom->x : ptzfst_val;

        bool is_ptz_idle = false;

        if (moveStatus && moveStatus->PanTilt && moveStatus->Zoom &&
            *moveStatus->PanTilt == tt__MoveStatus::IDLE && *moveStatus->Zoom == tt__MoveStatus::IDLE)
            is_ptz_idle = true;

        // 海康 NVR 的时候，没有 imaging 服务
        if (!is_real_has_imaging) {

            float is_idle = 0;
            if (is_ptz_idle) is_idle = 1;
            else is_idle = 0;

            set_rt_state(pos_p, pos_t, pos_z, 0.0f, is_idle,
                         ptzfst_val, ptzfst_val);
            return true;
        }

        _timg__GetStatusResponse getImgSettingsResp;
        _timg__GetStatus get_imaging_settings_req;
        get_imaging_settings_req.VideoSourceToken = vedio_token; {
            std::lock_guard<std::shared_mutex> g_proxy_imaging_state_mtx_lock(g_proxy_imaging_state_mtx);

            ret = digest_auth_call(proxy_imaging_state, imaging_status_da_info,
                                   &ImagingBindingProxy::GetStatus, &get_imaging_settings_req, getImgSettingsResp);

            if (ret != SOAP_OK) {
                err_action("获取 imaging status 失败", proxy_imaging_state.soap, ret);
                return false;
            }
        }

        bool is_focus_idle = false;

        if (!getImgSettingsResp.Status || !getImgSettingsResp.Status->FocusStatus20) {
            // 设备未返回聚焦状态，仅按 PTZ 判断空闲，聚焦坐标保留上次值
            const float ptz_only_idle = is_ptz_idle ? 1.0f : 0.0f;
            set_rt_state(pos_p, pos_t, pos_z, ptzfst_val, ptz_only_idle, ptzfst_val, ptzfst_val);
            return true;
        }

        auto &focus_positon = getImgSettingsResp.Status->FocusStatus20->Position;
        auto &focus_movestatus = getImgSettingsResp.Status->FocusStatus20->MoveStatus;

        // 大华 - focus 状态正常
        // 海康 - 运动时为 1，停止时为 UNKNOWN
        if (focus_movestatus == tt__MoveStatus::IDLE || focus_movestatus == tt__MoveStatus::UNKNOWN)
            is_focus_idle = true;

        float is_idle = 0;
        if (is_ptz_idle && is_focus_idle) is_idle = 1;
        else is_idle = 0;

        set_rt_state(pos_p, pos_t, pos_z, focus_positon, is_idle,
                     ptzfst_val, ptzfst_val);

        return true;
    }

    std::string OnvifController::capture_frame() {
        m_snapshot_url.clear();

        if (onvif_info.stream_info.snapshot_uri.empty()) {
            m_snapshot_url = init_snapshot_uri();
        } else {
            m_snapshot_url = onvif_info.stream_info.snapshot_uri;
        }

        return m_snapshot_url;
    }

    bool OnvifController::cam_action_controller(const int act_id, const float p, const float t, const float z,
                                                const float f) {
        switch (act_id) {
            case 0: // 走 ptz
            case 1:
            case 2:
            case 3:
            case 5:
            case 7:
                return ptz_continue_move(act_id);
            case 4: // 原点
                // return ptz_absolute_move(0, 0, 0);
                return ptz_goto_zero();
            case 6: // focus 走 imaging
            case 8:
                return imaging_focus_continue_move(act_id);
            case 9: // ptz anywhere
                return ptz_absolute_move(p, t, z);
            case 10: // ptz && focus absolute 运动
                return ptz_imaging_absolute_move(p, t, z, f);
            case 11: // focus absolute 运动
                return imaging_focus_absolute_move(f);
            case 12:
                return ptz_stop();
            case 13:
                return imaging_focus_stop();
            case 14:
                return ptz_set_zero();
            case 15:
                return imaging_iris_operation(0);
            case 16:
                return imaging_iris_operation(1);
            default:
                return false;
        }
    }

    bool OnvifController::ptz_absolute_move(const float p, const float t, const float z) {
        std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);

        _tptz__AbsoluteMoveResponse res;

        _tptz__AbsoluteMove get_ptz_absolute_move_req;
        get_ptz_absolute_move_req.ProfileToken = profile_token;

        tt__PTZVector *position = soap_new_tt__PTZVector(proxy_ptz.soap);

        tt__Vector2D *pantilt = soap_new_tt__Vector2D(proxy_ptz.soap);
        pantilt->x = p;
        pantilt->y = t;
        pantilt->space = &ptz_abs_pt_space;
        position->PanTilt = pantilt;

        tt__Vector1D *zoom_vector = soap_new_tt__Vector1D(proxy_ptz.soap);
        zoom_vector->x = z;
        zoom_vector->space = &ptz_abs_z_space;
        position->Zoom = zoom_vector;

        get_ptz_absolute_move_req.Position = position;

        int ret = digest_auth_call(proxy_ptz, ptz_da_info,
                                   &PTZBindingProxy::AbsoluteMove, &get_ptz_absolute_move_req, res);

        if (ret == SOAP_OK) {
            return true;
        }

        err_action("PTZ 绝对移动错误", proxy_ptz.soap, ret);
        return false;
    }

    bool OnvifController::ptz_continue_move(int act_id) {
        std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);
        _tptz__ContinuousMoveResponse res;

        tt__PTZSpeed *velocity = soap_new_tt__PTZSpeed(proxy_ptz.soap);

        // 正: 右、上、放大
        // 负: 左、下、缩小
        tt__Vector2D *pantilt = soap_new_tt__Vector2D(proxy_ptz.soap);
        pantilt->x = 0;
        pantilt->y = 0;
        pantilt->space = &ptz_continue_pt_space;

        tt__Vector1D *zoom_vector = soap_new_tt__Vector1D(proxy_ptz.soap);
        zoom_vector->x = 0;
        zoom_vector->space = &ptz_continue_z_space;

        switch (act_id) {
            case 0:
                zoom_vector->x = -0.5;
                break;
            case 1:
                pantilt->y = pt_speed;
                break;
            case 2:
                zoom_vector->x = 0.5;
                break;
            case 3:
                pantilt->x = -pt_speed;
                break;
            case 5:
                pantilt->x = pt_speed;
                break;
            case 7:
                pantilt->y = -pt_speed;
                break;
            default:
                break;
        }

        velocity->PanTilt = pantilt;
        velocity->Zoom = zoom_vector;

        _tptz__ContinuousMove get_ptz_continue_move_req;
        get_ptz_continue_move_req.ProfileToken = profile_token;

        get_ptz_continue_move_req.Velocity = velocity;

        int ret = digest_auth_call(proxy_ptz, ptz_da_info,
                                   &PTZBindingProxy::ContinuousMove, &get_ptz_continue_move_req, res);

        if (ret == SOAP_OK) {
            return true;
        }

        err_action("PTZ 连续移动错误", proxy_ptz.soap, ret);
        return false;
    }

    bool OnvifController::ptz_stop() {
        std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);
        _tptz__StopResponse res;
        _tptz__Stop get_ptz_stop_req;
        get_ptz_stop_req.ProfileToken = profile_token;

        auto ret = digest_auth_call(proxy_ptz, ptz_da_info,
                                    &PTZBindingProxy::Stop, &get_ptz_stop_req, res);

        if (ret == SOAP_OK) {
            return true;
        }
        err_action("PTZ 停止移动错误", proxy_ptz.soap, ret);
        return false;
    }

    bool OnvifController::imaging_focus_continue_move(int act_id) {
        std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);
        _timg__MoveResponse res;
        _timg__Move get_imaging_focus_continue_move_req;

        get_imaging_focus_continue_move_req.VideoSourceToken = vedio_token;
        get_imaging_focus_continue_move_req.Focus = soap_new_tt__FocusMove(proxy_imaging.soap);
        get_imaging_focus_continue_move_req.Focus->Continuous = soap_new_tt__ContinuousFocus(proxy_imaging.soap);

        switch (act_id) {
            case 6:
                get_imaging_focus_continue_move_req.Focus->Continuous->Speed = -.1;
                break;
            case 8:
                get_imaging_focus_continue_move_req.Focus->Continuous->Speed = .1;
                break;
            default:
                get_imaging_focus_continue_move_req.Focus->Continuous->Speed = 0.0;
                break;
        }

        auto ret = digest_auth_call(proxy_imaging, imaging_da_info,
                                    &ImagingBindingProxy::Move, &get_imaging_focus_continue_move_req, res);

        if (ret == SOAP_OK) {
            return true;
        }

        err_action("IMAGING Focus(continue) 错误", proxy_imaging.soap, ret);
        return false;
    }

    bool OnvifController::imaging_focus_absolute_move(float f) {
        std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);
        _timg__MoveResponse res;
        _timg__Move get_imaging_focus_absolute_move_req;

        get_imaging_focus_absolute_move_req.VideoSourceToken = vedio_token;
        get_imaging_focus_absolute_move_req.Focus = soap_new_tt__FocusMove(proxy_imaging.soap);
        get_imaging_focus_absolute_move_req.Focus->Absolute = soap_new_tt__AbsoluteFocus(proxy_imaging.soap);

        get_imaging_focus_absolute_move_req.Focus->Absolute->Position = f;

        auto ret = digest_auth_call(proxy_imaging, imaging_da_info,
                                    &ImagingBindingProxy::Move, &get_imaging_focus_absolute_move_req, res);

        if (ret == SOAP_OK) {
            return true;
        }

        err_action("IMAGING Focus(absolute) 错误", proxy_imaging.soap, ret);
        return false;
    }

    bool OnvifController::imaging_focus_stop() {
        std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);

        _timg__StopResponse res;
        _timg__Stop get_imaging_stop;
        get_imaging_stop.VideoSourceToken = vedio_token;

        auto ret = digest_auth_call(proxy_imaging, imaging_da_info,
                                    &ImagingBindingProxy::Stop, &get_imaging_stop, res);

        if (ret == SOAP_OK) {
            return true;
        }
        err_action("IMAGING Focus(stop) 错误", proxy_imaging.soap, ret);
        return false;
    }

    bool OnvifController::imaging_switch_focus_mode(int mod) {
        std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);

        // 获取当前的设置
        _timg__GetImagingSettings req_get;
        _timg__GetImagingSettingsResponse req_get_res;
        _timg__SetImagingSettings res_set;
        _timg__SetImagingSettingsResponse res_set_res;

        auto get_ret = digest_auth_call(proxy_imaging, imaging_da_info,
            &ImagingBindingProxy::GetImagingSettings, &req_get, req_get_res);
        if (get_ret == SOAP_OK) {
            res_set.ImagingSettings = req_get_res.ImagingSettings;

            tt__AutoFocusMode now_mode;

            if (mod==0) {
                now_mode = tt__AutoFocusMode::AUTO;
                printf("focus 切换到 AUTO\n");
            } else {
                now_mode = tt__AutoFocusMode::MANUAL;
                printf("focus 切换到 MANUAL\n");
            }

            res_set.ImagingSettings->Focus->AutoFocusMode = now_mode;
            auto set_ret = digest_auth_call(proxy_imaging, imaging_da_info,
                &ImagingBindingProxy::SetImagingSettings, &res_set, res_set_res);

            if (set_ret == SOAP_OK) {
                return true;
            } else {
                err_action("FOCUS 模式切换失败", proxy_imaging.soap, set_ret);
                return false;
            }
        }

        return false;
    }

    bool OnvifController::imaging_iris_operation(int opt) {
        std::lock_guard<std::shared_mutex> g_proxy_imaging_mtx_lock(g_proxy_imaging_mtx);

        // 获取 iris 当前值
        float now_iris = -100.0;
        _timg__GetImagingSettings get_imaging_settings_req;
        _timg__GetImagingSettingsResponse get_imaging_settings_res;
        get_imaging_settings_req.VideoSourceToken = vedio_token;

        auto get_ret = digest_auth_call(proxy_imaging, imaging_da_info,
                                        &ImagingBindingProxy::GetImagingSettings, &get_imaging_settings_req,
                                        get_imaging_settings_res);

        if (get_ret == SOAP_OK) {
            if (get_imaging_settings_res.ImagingSettings->Exposure != nullptr) {
                if (get_imaging_settings_res.ImagingSettings->Exposure->Iris != nullptr) {
                    now_iris = *get_imaging_settings_res.ImagingSettings->Exposure->Iris;
                } else {
                    // 海康球机，onvif 没有实现光圈调整 - 直接返回 true，即不做变化
                    return true;
                }
            }
        } else {
            err_action("光圈请求失败", proxy_imaging.soap, get_ret);
            return false;
        }

        // 设置 iris
        _timg__SetImagingSettings set_imaging_settings_req;
        _timg__SetImagingSettingsResponse set_imaging_settings_res;

        set_imaging_settings_req.VideoSourceToken = vedio_token;
        set_imaging_settings_req.ImagingSettings = get_imaging_settings_res.ImagingSettings;
        float set_iris = 0.0;
        if (opt == 0) set_iris = now_iris - 0.058824f;
        else set_iris = now_iris + 0.058824f;

        if (set_iris > 1.0) set_iris = 1.0f;
        else if (set_iris < 0.0) set_iris = 0.0f;

        *set_imaging_settings_req.ImagingSettings->Exposure->Iris = set_iris;

        auto set_ret = digest_auth_call(proxy_imaging, imaging_da_info,
                                        &ImagingBindingProxy::SetImagingSettings, &set_imaging_settings_req,
                                        set_imaging_settings_res);

        if (set_ret == SOAP_OK)
        {
        } else {
            err_action("光圈设置失败", proxy_imaging.soap, get_ret);
            return false;
        }

        return true;
    }

    bool OnvifController::ptz_imaging_absolute_move(float p, float t, float z, float f) {

        if (f != 0.0f) {
            imaging_switch_focus_mode(1);
        }

        if (ptz_absolute_move(p, t, z)) {

            if (f == 0.0f) {
                // imaging_switch_focus_mode(0);
                return true;
            }

            int count = 100; // 保证 10 秒

            while (count > 0) {
                get_rt_state();
                if (runtime_ptz_state.is_idle) {
                    for (int i = 0; i < 3; i++) {
                        imaging_focus_absolute_move(f);
                        std::this_thread::sleep_for(std::chrono::milliseconds(300));
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(300));
                    imaging_switch_focus_mode(0);
                    imaging_focus_absolute_move(f);
                    return true;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(300));
                count--;
            }

            imaging_focus_absolute_move(f);
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
            imaging_switch_focus_mode(0);
            return true;
        }

        imaging_switch_focus_mode(0);
        return false;
    }

    int OnvifController::pt_speed_set(int opt) {
        std::lock_guard<std::shared_mutex> g_speed_mtx_lock(g_proxy_speed_mtx);

        switch (opt) {
            case 0:
                break;
            case 101:
                pt_speed -= pt_speed_change;
                break;
            case 102:
                pt_speed += pt_speed_change;
                break;
            default:
                pt_speed = pt_speed_change * static_cast<float>(opt);
                break;
        }

        if (pt_speed >= 1.0) pt_speed = 1.0;
        if (pt_speed <= 0.0) pt_speed = pt_speed_change;
        return static_cast<int>(pt_speed / pt_speed_change);
    }

    void OnvifController::set_quit() {
        is_quit.store(true, std::memory_order_relaxed);
    }

    bool OnvifController::ptz_set_zero() {
        std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);
        _tptz__SetHomePosition setHomePosReq; // 请求结构体
        _tptz__SetHomePositionResponse setHomePosResp; // 响应结构体
        setHomePosReq.ProfileToken = profile_token;

        auto ret = digest_auth_call(proxy_ptz, ptz_da_info,
                                    &PTZBindingProxy::SetHomePosition, &setHomePosReq, setHomePosResp);

        if (ret == SOAP_OK) {
            return true;
        }
        err_action("PTZ set zero 错误", proxy_ptz.soap, ret);
        return false;
    }

    bool OnvifController::ptz_goto_zero() {
        std::lock_guard<std::shared_mutex> g_proxy_ptz_mtx_lock(g_proxy_ptz_mtx);
        _tptz__GotoHomePosition goto_home_position; // 请求结构体
        _tptz__GotoHomePositionResponse goto_home_position_response; // 响应结构体
        goto_home_position.ProfileToken = profile_token;

        auto ret = digest_auth_call(proxy_ptz, ptz_da_info,
                                    &PTZBindingProxy::GotoHomePosition, &goto_home_position,
                                    goto_home_position_response);

        if (ret == SOAP_OK) {
            return true;
        }
        err_action("PTZ goto zero 错误", proxy_ptz.soap, ret);
        return false;
    }

    MasterOnvifController::MasterOnvifController() {
        // 启动状态 loop
        std::thread t_loop_state([=] {
            t_fetch_nodes_state();
        });
        t_loop_state.detach();
    };

    MasterOnvifController::~MasterOnvifController() = default;

    bool MasterOnvifController::init_node(std::string &ip, std::string &uname, std::string &passwd, int channel_no) {
        auto it = map_onvif_node.find(ip);
        if (it != map_onvif_node.end()) {
            printf("%s:%d 已经存在\n", ip.c_str(), channel_no);
            return true;
        }

        try {
            // auto node = new OnvifController(ip, uname, passwd, channel_no);
            auto node = std::make_unique<OnvifController>(ip, uname, passwd, channel_no);
            // map_onvif_node[ip] = node;
            map_onvif_node.insert_or_assign(ip, std::move(node));
            runtimePTZstate node_state;
            map_onvif_state_of_all_nodes.insert_or_assign(ip, node_state);
        } catch (std::exception &e) {
            return false;
        }

        return true;
    }

    std::string MasterOnvifController::node_capture_frame(std::string &ip) {
        auto it = map_onvif_node.find(ip);
        if (it == map_onvif_node.end()) {
            return "ip 不存在";
        }

        return it->second->capture_frame();
    }

    std::string MasterOnvifController::node_get_last_error(std::string &ip) {
        auto it = map_onvif_node.find(ip);
        if (it == map_onvif_node.end()) {
            return "ip 不存在";
        }

        return it->second->get_last_error();
    }

    std::string MasterOnvifController::node_get_onvif_info(std::string &ip) {
        auto it = map_onvif_node.find(ip);
        if (it == map_onvif_node.end()) {
            return "ip 不存在";
        }

        return it->second->get_onvif_info();
    }

    std::string MasterOnvifController::node_get_rt_state(std::string &ip) {
        auto it = map_onvif_node.find(ip);
        if (it == map_onvif_node.end()) {
            return "ip 不存在";
        }

        return it->second->get_rt_state();
    }

    // void MasterOnvifController::node_get_rt_state(std::string &ip, runtimePTZstate *pt_zstate) {
    //     auto it = map_onvif_node.find(ip);
    //     it->second->get_rt_state(pt_zstate);
    // }

    std::string MasterOnvifController::get_state_of_all_nodes() {
        std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
        nlohmann::json j = map_onvif_state_of_all_nodes;
        return j.dump();
    }

    void MasterOnvifController::t_fetch_nodes_state() {
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(10));

            for (auto &it: map_onvif_node) {
                auto &ip = it.first; {
                    std::lock_guard<std::shared_mutex> g_state_mtx_lock(g_state_mtx);
                    map_onvif_state_of_all_nodes.at(ip) = it.second->runtime_ptz_state;
                }
            }
        }
    }

    int MasterOnvifController::node_pt_speed_set(std::string &ip, int opt) {
        auto it = map_onvif_node.find(ip);
        if (it == map_onvif_node.end()) {
            return 0;
        }

        return it->second->pt_speed_set(opt);
    }

    bool MasterOnvifController::node_cam_action_controller(std::string &ip, int act_id, float p, float t, float z,
                                                           float f) {
        auto it = map_onvif_node.find(ip);
        if (it == map_onvif_node.end()) {
            printf("%s 不存在\n", ip.c_str());
            return false;
        }

        return it->second->cam_action_controller(act_id, p, t, z, f);
    }
}
