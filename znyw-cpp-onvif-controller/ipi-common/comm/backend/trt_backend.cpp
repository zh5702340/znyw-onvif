//
// Created by qxx on 2025/11/17.
//

#include "trt_backend.h"
#include <string>

namespace InterfaceBackend {
    void TRTBackend::load_model(const std::string &weight_file) {
        std::ifstream infile(weight_file, std::ios::in | std::ios::binary); //二进制读方式打开
        if (!infile) {
            std::cout << "error: data file not exist. " << infile.exceptions() << std::endl;
            return;
        }
        infile.seekg(0, std::ios::end);
        auto sizi = infile.tellg();
        infile.seekg(0, std::ios::beg);

        std::vector<char> buf(sizi);
        infile.read(buf.data(), sizi);
        infile.close();
        load_model(buf.data(), buf.size());
    }

    void TRTBackend::load_model(const char *buf, size_t buf_size) {
        builder = nvinfer1::createInferBuilder(gLogger);
        CHECK_NULL(builder);
        // const uint32_t flag = 1U << static_cast<uint32_t>(nvinfer1::NetworkDefinitionCreationFlag::kSTRONGLY_TYPED);
        const uint32_t flag = 0;
        network = builder->createNetworkV2(flag);
        CHECK_NULL(network);
        runtime = nvinfer1::createInferRuntime(gLogger);
        CHECK_NULL(runtime);
        engine = runtime->deserializeCudaEngine(buf, buf_size);
        CHECK_NULL(engine);
        context = engine->createExecutionContext();
        CHECK_NULL(context);

        init_in_out();
        warm_up();
    }

    void TRTBackend::inference() {
        // 复制 cpu vec 到 tensor_buffers
        for (int i = 0; i < tensor_in_idx_vec.size(); ++i) {
            auto idx = tensor_in_idx_vec.at(i);
            if (i == 0)
                CHECK_CUDA(
                cudaMemcpyAsync(tensor_buffers[idx], host_input_vec0.data(), tensor_sizes_bytes[idx],
                    cudaMemcpyHostToDevice, inference_stream));
            if (i == 1)
                CHECK_CUDA(
                cudaMemcpyAsync(tensor_buffers[idx], host_input_vec1.data(), tensor_sizes_bytes[idx],
                    cudaMemcpyHostToDevice, inference_stream));
        }

        // 推理
        if (const bool status = context->enqueueV3(inference_stream); !status) {
            throw std::runtime_error("TensorRT enqueueV3 execution failed.");
        }

        // gpu 2 cpu
        for (int i = 0; i < tensor_out_idx_vec.size(); ++i) {
            auto idx = tensor_out_idx_vec.at(i);
            if (i == 0) {
                CHECK_CUDA(
                    cudaMemcpyAsync(host_output_arr0.data(), tensor_buffers[idx], tensor_sizes_bytes[idx],
                        cudaMemcpyDeviceToHost, inference_stream));
            }

            if (i == 1) {
                CHECK_CUDA(
                    cudaMemcpyAsync(host_output_arr1.data(), tensor_buffers[idx], tensor_sizes_bytes[idx],
                        cudaMemcpyDeviceToHost, inference_stream));
            }

            if (i == 2) {
                CHECK_CUDA(
                    cudaMemcpyAsync(host_output_arr2.data(), tensor_buffers[idx], tensor_sizes_bytes[idx],
                        cudaMemcpyDeviceToHost, inference_stream));
            }
        }
        // 等待全部完成
        CHECK_CUDA(cudaStreamSynchronize(inference_stream));
    }

    void TRTBackend::warm_up() {
        inference();
        printf("warm_up done ..\n");
    }

    void TRTBackend::init_in_out() {
        tensor_count = engine->getNbIOTensors();
        tensor_buffers = std::vector<void *>(tensor_count);
        tensor_sizes_bytes = std::vector<size_t>(tensor_count);

        tensor_in_idx_vec.clear();
        tensor_out_idx_vec.clear();
        for (int i = 0; i < tensor_count; ++i) {
            // 获取 tensor 的名字
            const char *tensor_name = engine->getIOTensorName(i);
            // 按名字获取 tensor 的类型 input 或者 output
            auto tensor_mode = engine->getTensorIOMode(tensor_name);
            // 按名字获取 tensor 的 shape
            auto dims = engine->getTensorShape(tensor_name);
            auto ndims = dims.nbDims;
            // 按名字获取 tensor 的 数据类型
            auto dtype = engine->getTensorDataType(tensor_name);
            size_t size_elements = 1;
            for (int j = 0; j < dims.nbDims; ++j) {
                size_elements *= dims.d[j];
            }
            size_t element_size = 0;

            switch (dtype) {
                case nvinfer1::DataType::kFLOAT:
                    element_size = sizeof(float);
                    break;
                case nvinfer1::DataType::kHALF:
                // element_size = sizeof(__half);break;
                case nvinfer1::DataType::kINT8:
                // element_size = sizeof(int8_t);break;
                case nvinfer1::DataType::kINT32:
                    element_size = sizeof(int32_t);
                    break;
                case nvinfer1::DataType::kBOOL:
                // element_size = sizeof(bool); break;
                default:
                    std::cerr << "Unsupported data type :" << static_cast<int>(dtype) << " ! just kFLOAT(float) kINT32(int32_t)" <<
                            std::endl;
                    exit(EXIT_FAILURE);
            }
            // 填充 buf
            const size_t size_bytes = size_elements * element_size; // 字节数

            printf("%s : %lu x %lu = %lu\n",tensor_name, size_elements, element_size, size_bytes);

            tensor_sizes_bytes.at(i) = size_bytes;
            CHECK_CUDA(cudaMalloc(&tensor_buffers[i], size_bytes));
            context->setTensorAddress(tensor_name, tensor_buffers[i]);

            // 按 input output 填充 shape
            if (tensor_mode == nvinfer1::TensorIOMode::kINPUT) {
                stInput in_shape{};
                if (ndims == 4) {
                    in_shape.batch = static_cast<int>(dims.d[0]);
                    in_shape.channel = static_cast<int>(dims.d[1]);
                    in_shape.height = static_cast<int>(dims.d[2]);
                    in_shape.width = static_cast<int>(dims.d[3]);
                } else if (ndims == 3) {
                    in_shape.batch = static_cast<int>(dims.d[0]);
                    in_shape.channel = 1;
                    in_shape.height = static_cast<int>(dims.d[1]);
                    in_shape.width = static_cast<int>(dims.d[2]);
                } else if (ndims == 2) {
                    in_shape.batch = 1;
                    in_shape.channel = 1;
                    in_shape.height = static_cast<int>(dims.d[0]);
                    in_shape.width = static_cast<int>(dims.d[1]);
                }

                if (in_count == 0) {
                    input_shape0 = in_shape;
                }
                if (in_count == 1) {
                    input_shape1 = in_shape;
                }
                in_count++;
                tensor_in_idx_vec.emplace_back(i);
            } else if (tensor_mode == nvinfer1::TensorIOMode::kOUTPUT) {
                stOutput out_shape{};
                if (ndims == 4) {
                    out_shape.batch = static_cast<int>(dims.d[0]);
                    out_shape.channel = static_cast<int>(dims.d[1]);
                    out_shape.height = static_cast<int>(dims.d[2]);
                    out_shape.width = static_cast<int>(dims.d[3]);
                } else if (ndims == 3) {
                    out_shape.batch = static_cast<int>(dims.d[0]);
                    out_shape.channel = 1;
                    out_shape.height = static_cast<int>(dims.d[1]);
                    out_shape.width = static_cast<int>(dims.d[2]);
                } else if (ndims == 2) {
                    out_shape.batch = static_cast<int>(dims.d[0]);
                    out_shape.channel = 1;
                    out_shape.height = 1;
                    out_shape.width = static_cast<int>(dims.d[1]);
                } else if (ndims == 1) {
                    out_shape.batch = 1;
                    out_shape.channel = 1;
                    out_shape.height = 1;
                    out_shape.width = static_cast<int>(dims.d[0]);
                }
                if (out_count == 0) {
                    output_shape0 = out_shape;
                }
                if (out_count == 1) {
                    output_shape1 = out_shape;
                }
                if (out_count == 2) {
                    output_shape2 = out_shape;
                }
                out_count++;
                tensor_out_idx_vec.emplace_back(i);
            }
        }

        // 创建一个新的 CUDA 流
        CHECK_CUDA(cudaStreamCreate(&inference_stream));

        // 填充 cpu vec
        host_input_vec0.resize(input_shape0.batch * input_shape0.channel * input_shape0.height * input_shape0.width);
        host_input_vec1.resize(input_shape1.batch * input_shape1.channel * input_shape1.height * input_shape1.width);

        host_output_arr0.resize(
            output_shape0.batch * output_shape0.channel * output_shape0.height * output_shape0.width);
        host_output_arr1.resize(
            output_shape1.batch * output_shape1.channel * output_shape1.height * output_shape1.width);
        host_output_arr2.resize(
            output_shape2.batch * output_shape2.channel * output_shape2.height * output_shape2.width);

        printf("######## INPUT  ########\n");
        printf("\tinput0  :  %d x %d x %d x %d\n", input_shape0.batch, input_shape0.channel, input_shape0.height,
               input_shape0.width);
        printf("\tinput1  :  %d x %d x %d x %d\n", input_shape1.batch, input_shape1.channel, input_shape1.height,
               input_shape1.width);
        printf("######## OUTPUT ########\n");
        printf("\toutput0:  %d x %d x %d x %d\n", output_shape0.batch, output_shape0.channel, output_shape0.height,
               output_shape0.width);
        printf("\toutput1:  %d x %d x %d x %d\n", output_shape1.batch, output_shape1.channel, output_shape1.height,
               output_shape1.width);
        printf("\toutput2:  %d x %d x %d x %d\n", output_shape2.batch, output_shape2.channel, output_shape2.height,
               output_shape2.width);
    }
}
