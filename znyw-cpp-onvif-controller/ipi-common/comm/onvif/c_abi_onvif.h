//
// Created by qxx on 2025/12/17.
//

#ifndef ONVIF_CONTROLLER_C_ABI_H
#define ONVIF_CONTROLLER_C_ABI_H
#ifdef __cplusplus
extern "C" {
#endif

    typedef struct OnvifHandle onvif_handle;
    typedef struct MasterOnvifHandle master_onvif_handle;

#ifdef _WIN32
    __declspec(dllexport) OnvifHandle * onvif_create(const char * ip, char * uname, char * passwd, int channel_no);
    __declspec(dllexport) void onvif_destroy(OnvifHandle * onvif_handle);
    __declspec(dllexport) int onvif_get_state(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    __declspec(dllexport) int onvif_get_last_error(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    __declspec(dllexport) int onvif_get_info(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    __declspec(dllexport) int onvif_get_snapshot_uri(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    __declspec(dllexport) bool onvif_controller(OnvifHandle * onvif_handle, int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);

    __declspec(dllexport) MasterOnvifHandle * master_onvif_create();
    __declspec(dllexport) void master_onvif_destroy(MasterOnvifHandle * master_onvif_handle);
    __declspec(dllexport) bool init_node(MasterOnvifHandle * master_onvif_handle, const char * ip, char * uname, char * passwd, int channel_no);
    __declspec(dllexport) int onvif_get_node_state(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    __declspec(dllexport) int onvif_get_node_last_error(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    __declspec(dllexport) int onvif_get_node_info(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    __declspec(dllexport) int onvif_get_node_snapshot_uri(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    __declspec(dllexport) bool onvif_node_controller(MasterOnvifHandle * master_onvif_handle, const char * ip, int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);
    __declspec(dllexport) int onvif_set_node_speed(MasterOnvifHandle * master_onvif_handle, const char * ip, int opt=0);
    __declspec(dllexport) int onvif_get_state_of_all_nodes(MasterOnvifHandle * master_onvif_handle, char *out_buf, int buf_size);
#elif __linux__
    OnvifHandle * onvif_create(const char * ip, char * uname, char * passwd, int channel_no);
    void onvif_destroy(OnvifHandle * onvif_handle);
    int onvif_get_state(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    int onvif_get_last_error(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    int onvif_get_info(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    int onvif_get_snapshot_uri(OnvifHandle * onvif_handle, char *out_buf, int buf_size);
    bool onvif_controller(OnvifHandle * onvif_handle, int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);

    MasterOnvifHandle * master_onvif_create();
    void master_onvif_destroy(MasterOnvifHandle * master_onvif_handle);
    bool init_node(MasterOnvifHandle * master_onvif_handle, const char * ip, char * uname, char * passwd, int channel_no);
    int onvif_get_node_state(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    int onvif_get_node_last_error(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    int onvif_get_node_info(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    int onvif_get_node_snapshot_uri(MasterOnvifHandle * master_onvif_handle, const char * ip, char *out_buf, int buf_size);
    bool onvif_node_controller(MasterOnvifHandle * master_onvif_handle, const char * ip, int act_id, float p = 0.0, float t = 0.0, float z = 0.0, float f = 0.0);
    int onvif_set_node_speed(MasterOnvifHandle * master_onvif_handle, const char * ip, int opt=0);
    int onvif_get_state_of_all_nodes(MasterOnvifHandle * master_onvif_handle, char *out_buf, int buf_size);

#endif

#ifdef __cplusplus
}



#endif

#endif //ONVIF_CONTROLLER_C_ABI_H