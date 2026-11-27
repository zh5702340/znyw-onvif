//
// Created by qxx on 2026/1/7.
//

#ifndef TEST_ONNXRUNTIME_ORT_BACKEND_H
#define TEST_ONNXRUNTIME_ORT_BACKEND_H

#pragma once

#include "interface_backend.h"
#include <onnxruntime/onnxruntime_cxx_api.h>
#include <vector>
#include <iostream>
#include <memory>

namespace InterfaceBackend {
    class ORTBackend : public InterfaceBackend {
    public:
        ORTBackend() : memory_info_cpu(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault)) {
            env = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_WARNING);

            // 参数 see this: https://onnxruntime.ai/docs/execution-providers/CUDA-ExecutionProvider.html#using-v2-provider-options-struct
            Ort::ThrowOnError(Ort::GetApi().CreateCUDAProviderOptions(&cuda_options));
            Ort::ThrowOnError(Ort::GetApi().UpdateCUDAProviderOptionsWithValue(cuda_options, "device_id", &device_id));

            session_options.SetIntraOpNumThreads(4);
            session_options.AppendExecutionProvider_CUDA_V2(*cuda_options);
            session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
            session_options.SetExecutionMode(ORT_SEQUENTIAL);
        } ;

        ~ORTBackend() override = default;

        void load_model(const std::string &weight_file) override;

        void load_model(const char *buf, size_t buf_size) override;

        void inference() override;

    protected:
        void init_in_out();

        void warm_up();

    protected:
        int in_count = 0;
        int out_count = 0;
        int device_id = 0;

    private:
        std::unique_ptr<Ort::Env> env;
        std::unique_ptr<Ort::Session> session;
        Ort::SessionOptions session_options;
        Ort::MemoryInfo memory_info_cpu;
        OrtCUDAProviderOptionsV2* cuda_options = nullptr;


        std::vector<std::string> vec_input_names;
        std::vector<const char*> input_names_ptrs;
        std::vector<std::vector<int64_t> > vec_input_shapes;
        std::vector<size_t> vec_input_size;
        std::vector<Ort::Value> input_ort_values;
        std::vector<const Ort::Value*> input_gpu_values_ptrs;


        std::vector<std::string> vec_output_names;
        std::vector<const char*> output_names_ptrs;
        std::vector<std::vector<int64_t> > vec_output_shapes;
        std::vector<size_t> vec_output_size;
    };
}
#endif //TEST_ONNXRUNTIME_ORT_BACKEND_H
