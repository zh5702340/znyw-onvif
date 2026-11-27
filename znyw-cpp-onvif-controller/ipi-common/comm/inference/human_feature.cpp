//
// Created by qxx on 2026/1/12.
//

#include "human_feature.h"

namespace Human {
    void HumanFeature::init(const char *buf, size_t buf_size) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(buf, buf_size);
    }

    void HumanFeature::init(const std::string &bin_file) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(bin_file);
    }

    std::vector<float> HumanFeature::process(cv::Mat &src) {
        pre_process(src);

        backend->inference();

        std::vector<float> feature(backend->host_output_arr0);

        return feature;
    }

    void HumanFeature::pre_process(cv::Mat &src) const {
        cv::Mat dst;
        cv::resize(src, dst, cv::Size(backend->input_shape0.width, backend->input_shape0.height));
        cv::cvtColor(dst, dst, cv::COLOR_BGR2RGB);

        // hwc 2 chw
        for (int c = 0; c < backend->input_shape0.channel; c++) {
            for (int i = 0; i < backend->input_shape0.height; i++) {
                for (int j = 0; j < backend->input_shape0.width; j++) {
                    const float pix = dst.ptr<uchar>(i)[j * backend->input_shape0.channel + c];
                    backend->host_input_vec0[c * backend->input_shape0.height * backend->input_shape0.width + i * backend->
                                            input_shape0.width + j] =
                            static_cast<float>((pix / 255.0 - mean[c]) / std[c]);
                }
            }
        }
    }


}