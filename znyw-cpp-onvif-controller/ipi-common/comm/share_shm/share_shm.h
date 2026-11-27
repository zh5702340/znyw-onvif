//
// Created by qxx on 2026/2/28.
//

#ifndef CPP_IPI_SHARE_SHM_H
#define CPP_IPI_SHARE_SHM_H

#pragma once

#include <cstdint>
#include <semaphore.h>
#include <fcntl.h>
#include <iostream>
#include <ostream>
#include <sys/mman.h>
#include <sys/stat.h>
#include <string>
#include <unistd.h>
#include <vector>
#include <json.hpp>
#include "magic_enum/magic_enum.hpp"



// 业务状态，适用于摄像头抓图、热成像获取热图
enum EnBusinessState {
    OFF, // 关闭
    ON // 开启
};

// 设备网络状态
enum EnDevNetState {
    UNKNOWN,
    ONLINE,
    OFFLINE,
    RELOGIN,        // 重启动
};

// 设备业务状态
enum EnDevBusinessState {
    IDLE, // 闲
    BUSY, // 忙
    PATROL, // 巡检
    FOLLOW, // human follow
    ALARM, // 报警
};

struct StPTZStatus {
    EnDevBusinessState state;
    float P;
    float T;
    float Z;
    float F;
};

// frame 检测结果 - 至多保存 20 个
struct StDetectInfo {
    int bbox_human[4 * 20];
    int bbox_face[4 * 20];
    char face_names[20 * 20];
};

// 摄像头抓图
struct StFrameData {
    uint64_t ts = 0;
    uint64_t img_size{};
    char img_data[1 * 1024 * 1024]{}; // 1 M
    StDetectInfo detect_info{};
};

// 热成像热图
struct StTemperatureData {
    uint64_t ts = 0;
    uint width{};
    uint height{};
    float temperature[512 * 256]{}; // 512k
};

// 设备数据
struct StDevMemData {
    char ip[20]{};
    int channel_normal = 0; // 通道 - 可见光
    int channel_temperature = -1; // 通道 - 热成像
    EnDevNetState device_state = UNKNOWN;
    EnDevBusinessState device_business_state = IDLE;
    StPTZStatus ptz_status{};
    EnBusinessState frame_state = OFF;
    EnBusinessState temperature_state = OFF;
    StFrameData frame_data;
    StTemperatureData temperature_data;
};

struct StDevInfo {
    std::string ip;
    int port;
    std::string uname;
    std::string passwd;
    int channel_normal = 0;
    int channel_temperature = -1;
};

inline void from_json(const nlohmann::json &j, StDevInfo &a) {
    j.at("ip").get_to(a.ip);
    j.at("port").get_to(a.port);
    j.at("uname").get_to(a.uname);
    j.at("passwd").get_to(a.passwd);
    j.at("channel_normal").get_to(a.channel_normal);
    j.at("channel_temperature").get_to(a.channel_temperature);
}

// 共享数据
struct StDevShmInfo {
    bool shm_done = false;
    bool sem_done = false;
    std::string name_shm;
    std::string name_sem;
    int shm_id = -1;
    StDevMemData *shm_ptr = nullptr;
    sem_t *sem_lock = nullptr;
};

// 传递参数
struct StShmParam {
    StDevInfo dev_info;
    StDevShmInfo dev_shm_info{};
};

enum EnShmState {
    NOT_EXIST, // 不存在，初始化完成
    EXIST_AND_SIZE_EQUAL, // 存在且 size 相等
    EXIST_AND_SIZE_NOT_EQUAL, // 存在但 size 不相等，需要 unlink 再重新初始化
};

inline void init_shm_name(const std::string &ip, std::string &shm_name, std::string &sem_name) {
    shm_name = "/shm.ipi_" + ip;
    sem_name = "/ipi_" + ip;
}

inline void init_shm_char_name(const std::string &ip, char *shm_name, char *sem_name) {
    sprintf(shm_name, "/shm.ipi_%s", ip.c_str());
    sprintf(sem_name, "/ipi_%s", ip.c_str());
}

inline void unlink_shm(StShmParam *master_shm) {
    auto &shm_done = master_shm->dev_shm_info.shm_done;
    auto &shm_name = master_shm->dev_shm_info.name_shm;
    auto &shm_id = master_shm->dev_shm_info.shm_id;
    auto &shm_ptr = master_shm->dev_shm_info.shm_ptr;

    if (shm_id != -1) {
        close(shm_id);
        shm_unlink(shm_name.c_str());
        shm_id = -1;
    };

    if (shm_ptr != nullptr) {
        munmap(shm_ptr, sizeof(StDevMemData));
        shm_ptr = nullptr;
    }

    shm_done = false;
}

inline void open_shm(StShmParam *master_shm) {
    EnShmState shm_state = NOT_EXIST;

    auto &shm_done = master_shm->dev_shm_info.shm_done;
    auto &shm_name = master_shm->dev_shm_info.name_shm;
    auto &shm_id = master_shm->dev_shm_info.shm_id;
    auto &shm_ptr = master_shm->dev_shm_info.shm_ptr;

    int shm_fd = shm_open(shm_name.c_str(), O_RDWR, 0);

    if (shm_fd == -1) {
        shm_state = NOT_EXIST;
    } else {
        struct stat sb{};
        fstat(shm_fd, &sb);
        if (sb.st_size != sizeof(StDevMemData)) {
            shm_state = EXIST_AND_SIZE_NOT_EQUAL;
        } else {
            shm_state = EXIST_AND_SIZE_EQUAL;
        }
    }

    // printf("%s shm_state = %d\n", master_shm->dev_info.ip.c_str(), shm_state);

    // 存在，但结构没有改变
    if (shm_state == EXIST_AND_SIZE_NOT_EQUAL) {
        shm_id = shm_fd;
    }

    // 存在,结构有变化, unlink 并重新初始化
    if (shm_state == EXIST_AND_SIZE_NOT_EQUAL) {
        // unlink
        shm_id = shm_fd;
        unlink_shm(master_shm);

        // open
        mode_t old_mask = umask(0);
        shm_fd = shm_open(shm_name.c_str(), O_CREAT | O_EXCL | O_RDWR, 0666);
        umask(old_mask);
        if (shm_fd == -1) {
            std::cerr << master_shm->dev_info.ip << " shm_open failed: " << shm_name << ": " << errno << std::endl;
            return;
        }
        shm_id = shm_fd;

        // 分配内存
        if (ftruncate(shm_fd, sizeof(StDevMemData)) == -1) {
            std::cerr << master_shm->dev_info.ip << " ftruncate failed: " << shm_name << ": " << errno << std::endl;
            return;
        }
    }

    if (shm_state == NOT_EXIST) {
        // open
        shm_fd = shm_open(shm_name.c_str(), O_CREAT | O_EXCL | O_RDWR, 0666);
        if (shm_fd == -1) {
            std::cerr << master_shm->dev_info.ip << " shm_open failed: " << shm_name << ": " << errno << std::endl;
            return;
        }
        shm_id = shm_fd;

        // 分配内存
        if (ftruncate(shm_fd, sizeof(StDevMemData)) == -1) {
            std::cerr << master_shm->dev_info.ip << " ftruncate failed: " << shm_name << ": " << errno << std::endl;
            return;
        }
    }

    // 映射
    auto shared_mem_ptr = static_cast<StDevMemData *>(mmap(nullptr, sizeof(StDevMemData), PROT_READ | PROT_WRITE,
                                                           MAP_SHARED, shm_fd, 0));
    if (shared_mem_ptr == MAP_FAILED) {
        std::cerr << master_shm->dev_info.ip << " mmap failed" << shm_name << ": " << errno << std::endl;
        unlink_shm(master_shm);
        return;
    }
    shm_ptr = shared_mem_ptr;

    shm_done = true;
}

inline void unlink_sem(StShmParam *master_shm) {
    auto &sem_name = master_shm->dev_shm_info.name_sem;
    auto &sem = master_shm->dev_shm_info.sem_lock;
    auto &sem_done = master_shm->dev_shm_info.sem_done;

    if (sem != nullptr) {
        sem_close(sem);
        sem_unlink(sem_name.c_str());
        sem = nullptr;
    }

    sem_done = false;
}

inline void open_sem(StShmParam *master_shm) {
    EnShmState sem_state = NOT_EXIST;
    const auto &sem_lock_name = master_shm->dev_shm_info.name_sem;

    auto sem_fd = sem_open(sem_lock_name.c_str(), O_RDWR);
    if (sem_fd == SEM_FAILED) {
        if (errno == ENOENT) sem_state = NOT_EXIST;
        else {
            std::cerr << master_shm->dev_info.ip << " sem_open failed: " << sem_lock_name << ": " << errno << std::endl;
            return;
        }
    } else {
        sem_state = EXIST_AND_SIZE_EQUAL;
    }

    // printf("%s sem_state = %d\n", master_shm->dev_info.ip.c_str(), sem_state);

    // 存在，unlink
    if (sem_state == EXIST_AND_SIZE_EQUAL) {
        master_shm->dev_shm_info.sem_lock = sem_fd;
        unlink_sem(master_shm);
    }

    // 新建 sem
    mode_t old_mask = umask(0);
    sem_fd = sem_open(sem_lock_name.c_str(), O_CREAT | O_EXCL, 0666, 1); // 初始值为 1
    umask(old_mask);
    if (sem_fd == SEM_FAILED) {
        std::cerr << master_shm->dev_info.ip << " sem_open init failed: " << sem_lock_name << ": " << errno <<
                std::endl;
        master_shm->dev_shm_info.sem_done = false;
        return;
    }

    master_shm->dev_shm_info.sem_lock = sem_fd;
    master_shm->dev_shm_info.sem_done = true;
}

inline bool slave_init_share_mem(StShmParam *slave_mem) {
    // 初始化
    std::string shm_name, sem_name;
    auto &ip = slave_mem->dev_info.ip;
    init_shm_name(ip, shm_name, sem_name);

    slave_mem->dev_shm_info.name_shm = shm_name;
    slave_mem->dev_shm_info.name_sem = sem_name;

    auto shm_fd = shm_open(shm_name.c_str(), O_RDWR, 0);
    if (shm_fd == -1) {
        std::cerr << slave_mem->dev_info.ip << " slave shm_open failed: " << shm_name << ": " << errno << std::endl;
        return false;
    }
    slave_mem->dev_shm_info.shm_id = shm_fd;

    auto shared_mem_ptr = static_cast<StDevMemData *>(mmap(nullptr, sizeof(StDevMemData), PROT_READ | PROT_WRITE,
                                                           MAP_SHARED, shm_fd, 0));
    if (shared_mem_ptr == MAP_FAILED) {
        std::cerr << slave_mem->dev_info.ip << " mmap failed" << shm_name << ": " << errno << std::endl;
        unlink_shm(slave_mem);
        return false;
    }
    slave_mem->dev_shm_info.shm_ptr = shared_mem_ptr;
    slave_mem->dev_shm_info.shm_done = true;

    auto sem_fd = sem_open(sem_name.c_str(), O_RDWR);
    if (sem_fd == SEM_FAILED) {
        std::cerr << slave_mem->dev_info.ip << " sem_open failed: " << sem_name << ": " << errno << std::endl;
        return false;
    }
    slave_mem->dev_shm_info.sem_lock = sem_fd;
    slave_mem->dev_shm_info.sem_done = true;

    return true;
}

inline bool master_init_share_mem(StShmParam *master_shm) {
    // 初始化
    auto &ip = master_shm->dev_info.ip;

    std::string shm_name, sem_name;
    init_shm_name(ip, shm_name, sem_name);

    master_shm->dev_shm_info.name_shm = shm_name;
    master_shm->dev_shm_info.name_sem = sem_name;

    open_shm(master_shm);
    open_sem(master_shm);

    if (master_shm->dev_shm_info.shm_done && master_shm->dev_shm_info.sem_done) {
        return true;
    }

    if (!master_shm->dev_shm_info.shm_done) unlink_shm(master_shm);
    if (!master_shm->dev_shm_info.sem_done) unlink_sem(master_shm);

    return false;
}



#endif //CPP_IPI_SHARE_SHM_H
