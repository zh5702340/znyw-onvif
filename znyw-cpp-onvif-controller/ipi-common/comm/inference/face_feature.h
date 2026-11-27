//
// Created by qxx on 2026/1/8.
//

#ifndef CPP_IPI_FOLLOW_ARCFACE_H
#define CPP_IPI_FOLLOW_ARCFACE_H

#pragma once

#include <iostream>
#include <cmath>
#include <codecvt>
#include <regex>

#include "interface_backend.h"
#include "opencv2/opencv.hpp"


namespace FaceFeature {
    class FaceFeature {
    public:
        FaceFeature() = default;

        virtual ~FaceFeature() = default;

        void init(const std::string &bin_file);

        void init(const char *buf, size_t buf_size);

        void get_feature(cv::Mat &src, std::vector<float> & feature);

    private:
        void pre_process(cv::Mat &src) const;

        std::unique_ptr<InterfaceBackend::InterfaceBackend> backend;

    protected:
        float img_mean[3] = {.5, .5, .5};
        float img_std[3] = {.5, .5, .5};
        int feature_dim{};
    };
}
#endif //CPP_IPI_FOLLOW_ARCFACE_H
