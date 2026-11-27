//
// Created by qxx on 2025/11/17.
//

#ifndef TEST_TRT_TRT_BACKEND_H
#define TEST_TRT_TRT_BACKEND_H

#pragma once

#include "interface_backend.h"
#ifdef BACKEND_TENSORRT
#include <iostream>
#include <fstream>     // 用于读取引擎文件
#include <vector>
#include <cuda_runtime.h> // CUDA Runtime API
#include <NvInfer.h>      // TensorRT Core API
#include <cuda_fp16.h>

// Logger 类：用于接收 TensorRT 内部的日志消息
inline class Logger : public nvinfer1::ILogger {
public:
    void log(Severity severity, const char* msg) noexcept override {
        // 将 TensorRT 的日志级别映射到标准输出流
        if (severity <= Severity::kWARNING) { // 输出 WARNING 及以上级别的日志
            std::cout << msg << std::endl;
        }
    }
} gLogger; // 全局 Logger 实例

// 宏定义：用于简化 CUDA 错误检查
#define CHECK_CUDA(call) \
do { \
cudaError_t error = call; \
if (error != cudaSuccess) { \
std::cerr << "CUDA error at " << __FILE__ << ":" << __LINE__ << " - " << cudaGetErrorString(error) << std::endl; \
exit(EXIT_FAILURE); \
} \
} while(0)

// 宏定义：用于简化 TensorRT 错误检查 (注意：TRT 10.x 中很多函数返回 void，检查需结合上下文或状态查询)
// 这里主要检查指针分配等
#define CHECK_NULL(ptr) \
do { \
if ((ptr) == nullptr) { \
std::cerr << "NULL pointer error at " << __FILE__ << ":" << __LINE__ << std::endl; \
exit(EXIT_FAILURE); \
} \
} while(0)

namespace InterfaceBackend {

    class TRTBackend : public InterfaceBackend {
    public:
        TRTBackend() = default;

        ~TRTBackend() override = default;

        void load_model(const std::string &weight_file) override;

        void load_model(const char *buf, size_t buf_size) override;

        void inference() override;

    protected:
        void init_in_out();

        void warm_up();

    protected:
        int tensor_count = 0;
        cudaStream_t inference_stream{};

        nvinfer1::IBuilder* builder = nullptr;
        nvinfer1::INetworkDefinition* network = nullptr;
        nvinfer1::IRuntime* runtime = nullptr;
        nvinfer1::ICudaEngine* engine = nullptr;
        nvinfer1::IExecutionContext* context = nullptr;
        std::vector<void*> tensor_buffers;
        std::vector<size_t> tensor_sizes_bytes;

        std::vector<int> tensor_in_idx_vec;
        std::vector<int> tensor_out_idx_vec;

        int out_count = 0;
        int in_count = 0;
    };
}
#endif
#endif //TEST_TRT_TRT_BACKEND_H
