//
// Created by qxx on 2025/11/15.
//

#ifndef CPP_IPI_INFERENCE_PPOCR_H
#define CPP_IPI_INFERENCE_PPOCR_H

#pragma once

#include "interface_backend.h"

namespace PPocr {
    class RecPPocr {
    public:
        RecPPocr() = default;

        ~RecPPocr() = default;

        void init(const std::string &weight_file, const std::string &label_file);

        void init(const char *weight_buf, size_t buf_size, const char *label_buf, size_t label_buf_size);

        void process(const cv::Mat &src, std::vector<std::string> &outs);

    protected:
        std::unique_ptr<InterfaceBackend::InterfaceBackend> backend;

        std::vector<int> vec_out_char_idx;
        std::vector<std::string> labels;

    protected:
        void init_labels(const std::string &label_file);

        void init_labels(const char *buf, size_t len);

        void init_task();

        void pre_process(const cv::Mat &src) const;

        void run_process() const;

        void rec_argmax();

        void rec_get_char(std::vector<std::string> &outs) const;
    };
}


#endif //CPP_IPI_INFERENCE_PPOCR_H
