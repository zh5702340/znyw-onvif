//
// Created by qxx on 2025/11/15.
//

#ifndef CPP_IPI_INFERENCE_MNN_BACKEND_H
#define CPP_IPI_INFERENCE_MNN_BACKEND_H

#pragma once

#include "interface_backend.h"
#ifdef BACKEND_MNN
#include <MNN/Interpreter.hpp>

namespace InterfaceBackend {
    using namespace MNN;

    class MNNBackend : public InterfaceBackend {
    public:
        MNNBackend() = default;

        ~MNNBackend() override = default;

        void load_model(const std::string &weight_file) override;

        void load_model(const char *buf, size_t buf_size) override;

        void inference() override;

    protected:
        void init_in_out();

        void warm_up();

    protected:
        int numThread = 2;

        int in_count = 0;
        int out_count = 0;

        Tensor *host_output_vec0{};
        Tensor *host_output_vec1{};
        Tensor *host_output_vec2{};

        RuntimeInfo runtimeInfo;
        std::shared_ptr<Interpreter> net;
        Session *session{};

        Tensor *input0{};
        Tensor *input1{};

        Tensor *output0{};
        Tensor *output1{};
        Tensor *output2{};
    };
}
#endif
#endif //CPP_IPI_INFERENCE_MNN_BACKEND_H
