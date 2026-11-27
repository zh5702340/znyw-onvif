//
// Created by qxx on 2026/1/9.
//

#ifndef CPP_IPI_FOLLOW_HUMAN_DET_H
#define CPP_IPI_FOLLOW_HUMAN_DET_H

#pragma once
#include "interface_backend.h"
#include <yoloV8.h>

typedef struct DetHumanInfo {
    cv::Rect2i rect;
    cv::Mat human;
} DetHumanInfo;

namespace Human {
    class HumanDet {
    public:
        HumanDet() = default;

        ~HumanDet() = default;

        void init(const char *buf, size_t buf_size);

        void init(const std::string &bin_file);

        std::vector<DetHumanInfo> process(cv::Mat &src);

    private:
        bool is_test = true;

        float human_conf_thresh = .7;

        YoloV8::YoloV8Det human_det;
        std::vector<stYoloDetOut> det_outs;

    };
}
#endif //CPP_IPI_FOLLOW_HUMAN_DET_H
