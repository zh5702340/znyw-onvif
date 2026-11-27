//
// Created by qxx on 2026/1/9.
//

#ifndef CPP_IPI_FOLLOW_HUMAN_FEATURE_H
#define CPP_IPI_FOLLOW_HUMAN_FEATURE_H

#pragma once
#include "interface_backend.h"


namespace Human {
    class HumanFeature {
    public:
        HumanFeature() = default;

        ~HumanFeature() = default;

        void init(const char *buf, size_t buf_size);

        void init(const std::string &bin_file);

        std::vector<float> process(cv::Mat &src);

    private:
        void pre_process(cv::Mat &src) const;

        std::unique_ptr<InterfaceBackend::InterfaceBackend> backend;

    protected:
        float mean[3] = {0.485, 0.456, 0.406};
        float std[3] = {0.229, 0.224, 0.225};
    };
}

#endif //CPP_IPI_FOLLOW_HUMAN_FEATURE_H
