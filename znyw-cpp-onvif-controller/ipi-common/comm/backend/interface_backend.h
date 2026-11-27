//
// Created by qxx on 2025/11/15.
//

#ifndef CPP_IPI_INFERENCE_INTERFACE_BACKEND_H
#define CPP_IPI_INFERENCE_INTERFACE_BACKEND_H

#pragma once
#include <opencv2/opencv.hpp>

struct stInput {
    int batch = 1;
    int channel = 1;
    int height = 1;
    int width = 1;
};

struct stOutput {
    int batch = 1;
    int channel = 1;
    int height = 1;
    int width = 1;
};

namespace InterfaceBackend {
    class InterfaceBackend {
    public:
        virtual ~InterfaceBackend() = default;

        virtual void load_model(const std::string &weight_file) = 0;

        virtual void load_model(const char *buf, size_t buf_size) = 0;

        virtual void inference() = 0;

    public:
        stInput input_shape0 = {1, 1, 1,1};
        stInput input_shape1 = {1, 1, 1,1};
        stOutput output_shape0 = {1, 1, 1,1};
        stOutput output_shape1 = {1, 1, 1,1};
        stOutput output_shape2 = {1, 1, 1,1};

        std::vector<float> host_input_vec0;
        std::vector<float> host_input_vec1;
        std::vector<float> host_output_arr0;
        std::vector<float> host_output_arr1;
        std::vector<float> host_output_arr2;
    };

    std::unique_ptr<InterfaceBackend> create_backend();
}
#endif //CPP_IPI_INFERENCE_INTERFACE_BACKEND_H
