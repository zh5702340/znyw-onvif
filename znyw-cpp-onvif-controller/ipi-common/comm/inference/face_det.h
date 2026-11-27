//
// Created by qxx on 2026/1/8.
//

#ifndef CPP_IPI_FOLLOW_RETINAFACE_H
#define CPP_IPI_FOLLOW_RETINAFACE_H

#pragma once

#include "interface_backend.h"
#include <face_utils.h>

typedef struct DetFaceInfo {
    cv::Rect2i rect;
    cv::Mat ori_face;
    cv::Mat align_face;
    std::vector<float> feature;
} DetFaceInfo;

namespace FaceDet {
    class FaceDet {
    public:
        FaceDet() = default;

        virtual ~FaceDet() = default;

        void init(const char *buf, size_t buf_size, const char *buf_prior, size_t buf_prior_size);

        void init(const std::string & bin_file, const std::string & prior_file);

        std::vector<DetFaceInfo> process(cv::Mat &src);

    private:
        void pre_process(const cv::Mat &src) const;

        void decode(cv::Mat &src, std::vector<DetFaceInfo> &face_infos);

        void init_out_seq();

        static void check_boxes(const cv::Mat &src, std::vector<std::vector<float>> & boxes);

    protected:
        bool is_test = true;

        cv::Mat mat_arcface_src;

        float confidence_threshold = .7;
        float nms_threshold = .4;
        int keep_top_k = 750;
        float resize_ratio = 1.0;
        int align_dim = 112;
        std::vector<int> mean = {104, 117, 123};
        std::vector<float> variance = {0.1, 0.2};

        float prior_data[16800][4] = {0};
        float arcface_src[10] = {38.2946, 51.6963, 73.5318, 51.5014, 56.0252, 71.7366, 41.5493, 92.3655, 70.7299, 92.2041};

        std::vector<float> *loc{};
        std::vector<float> *conf{};
        std::vector<float> *landms{};
        stOutput *loc_shape = nullptr;
        stOutput *conf_shape = nullptr;
        stOutput *landms_shape = nullptr;

        std::unique_ptr<InterfaceBackend::InterfaceBackend> backend;
    };


}


#endif //CPP_IPI_FOLLOW_RETINAFACE_H
