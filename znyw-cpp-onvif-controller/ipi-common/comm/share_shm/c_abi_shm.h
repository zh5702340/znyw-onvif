//
// Created by qxx on 2026/3/3.
//

#ifndef CPP_IPI_DEV_COLLECTION_C_ABI_H
#define CPP_IPI_DEV_COLLECTION_C_ABI_H

#ifdef __cplusplus
extern "C" {
#endif



    typedef  struct DevCollectionMaster master_handle;

    DevCollectionMaster * master_create();
    void master_destroy(DevCollectionMaster * master_handle);
    int init_node(DevCollectionMaster * master_handle, char * req_str, char * buf, int buf_size);
    int set_node_collection_state(DevCollectionMaster * master_handle, char * req_str, char * buf, int buf_size);
    int get_node_temperature_xy(DevCollectionMaster * master_handle, char * req_str, char * buf, int buf_size);
    int get_node_temperature_rect(DevCollectionMaster * master_handle, char * req_str, char * buf, int buf_size);
    int get_nodes_status(DevCollectionMaster * master_handle, char * buf, int buf_size);
#ifdef __cplusplus
}




#endif
#endif