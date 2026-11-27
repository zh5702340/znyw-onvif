//
// Created by qxx on 2026/1/9.
//

#include <face_feature.h>

namespace FaceFeature {
    void FaceFeature::init(const std::string &bin_file) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(bin_file);
        feature_dim = backend->output_shape0.width;
    }

    void FaceFeature::FaceFeature::init(const char *buf, const size_t buf_size) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(buf, buf_size);
        feature_dim = backend->output_shape0.width;
    }

    void FaceFeature::get_feature(cv::Mat &src, std::vector<float> & feature) {
        feature.clear();

        pre_process(src);

        backend->inference();

        feature.resize(feature_dim);

        std::memcpy(feature.data(), backend->host_output_arr0.data(), feature_dim);
    }

    void FaceFeature::pre_process(cv::Mat &src) const {
        for (int c = 0; c < backend->input_shape0.channel; c++) {
            for (int i = 0; i < backend->input_shape0.height; i++) {
                for (int j = 0; j < backend->input_shape0.width; j++) {
                    float pix = src.ptr<uchar>(i)[j * 3 + c];
                    backend->host_input_vec0[c * backend->input_shape0.height * backend->input_shape0.width + i * backend->input_shape0.width + j] =
                            static_cast<float>(pix / 255.0 - img_mean[c]) / img_std[c];
                }
            }
        }

    }


}