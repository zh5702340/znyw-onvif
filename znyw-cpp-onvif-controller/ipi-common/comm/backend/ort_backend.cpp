//
// Created by qxx on 2026/1/7.
//

#include "ort_backend.h"

#include <unistd.h>

namespace InterfaceBackend {
    void ORTBackend::load_model(const std::string &weight_file) {
        session = std::make_unique<Ort::Session>(*env, weight_file.c_str(), session_options);
        init_in_out();
    }

    void ORTBackend::load_model(const char *buf, size_t buf_size) {
        session = std::make_unique<Ort::Session>(*env, buf, buf_size, session_options);
        init_in_out();
    }

    void ORTBackend::init_in_out() {
        Ort::AllocatorWithDefaultOptions allocator;

        // 处理输入
        size_t num_input_nodes = session->GetInputCount();
        for (size_t i = 0; i < num_input_nodes; i++) {
            auto input_name = session->GetInputNameAllocated(i, allocator);
            vec_input_names.emplace_back(input_name.get());

            Ort::TypeInfo type_info = session->GetInputTypeInfo(i);
            auto tensor_info = type_info.GetTensorTypeAndShapeInfo();

            auto _shape = tensor_info.GetShape();
            vec_input_shapes.emplace_back(_shape);

            auto _type = tensor_info.GetElementType();
            // vec_input_types.emplace_back(_type);

            size_t _in_elements = 1;
            for (const auto dim: _shape) {
                _in_elements *= dim;
            }
            vec_input_size.emplace_back(_in_elements);

            stInput input_shape{};
            if (_shape.size() == 4) {
                input_shape.batch = static_cast<int>(_shape.at(0));
                input_shape.channel = static_cast<int>(_shape.at(1));
                input_shape.height = static_cast<int>(_shape.at(2));
                input_shape.width = static_cast<int>(_shape.at(3));
            } else if (_shape.size() == 3) {
                input_shape.batch = static_cast<int>(_shape.at(0));
                input_shape.channel = 1;
                input_shape.height = static_cast<int>(_shape.at(1));
                input_shape.width = static_cast<int>(_shape.at(2));
            } else if (_shape.size() == 2) {
                input_shape.batch = 1;
                input_shape.channel = 1;
                input_shape.height = static_cast<int>(_shape.at(0));
                input_shape.width = static_cast<int>(_shape.at(1));
            }

            if (in_count == 0) {
                input_shape0 = input_shape;
                host_input_vec0.resize(_in_elements);
            }

            if (in_count == 1) {
                input_shape1 = input_shape;
                host_input_vec1.resize(_in_elements);
            }

            in_count++;
        }
        for (const auto& name : vec_input_names) input_names_ptrs.emplace_back(name.c_str());


        // 处理输出
        size_t num_output_nodes = session->GetOutputCount();
        for (size_t i = 0; i < num_output_nodes; i++) {
            auto output_name = session->GetOutputNameAllocated(i, allocator);
            vec_output_names.emplace_back(std::string(output_name.get()).c_str());

            Ort::TypeInfo type_info = session->GetOutputTypeInfo(i);
            auto tensor_info = type_info.GetTensorTypeAndShapeInfo();

            auto _shape = tensor_info.GetShape();
            vec_output_shapes.emplace_back(_shape);

            auto _type = tensor_info.GetElementType();
            // vec_output_types.emplace_back(_type);

            size_t _out_elements = 1;
            for (const auto dim: _shape) {
                _out_elements *= dim;
            }
            vec_output_size.emplace_back(_out_elements);

            stOutput output_shape{};
            if (_shape.size() == 4) {
                output_shape.batch = static_cast<int>(_shape.at(0));
                output_shape.channel = static_cast<int>(_shape.at(1));
                output_shape.height = static_cast<int>(_shape.at(2));
                output_shape.width = static_cast<int>(_shape.at(3));
            } else if (_shape.size() == 3) {
                output_shape.batch = static_cast<int>(_shape.at(0));
                output_shape.channel = 1;
                output_shape.height = static_cast<int>(_shape.at(1));
                output_shape.width = static_cast<int>(_shape.at(2));
            } else if (_shape.size() == 2) {
                output_shape.batch = static_cast<int>(_shape.at(0));
                output_shape.channel = 1;
                output_shape.height = 1;
                output_shape.width = static_cast<int>(_shape.at(1));
            } else if (_shape.size() == 1) {
                output_shape.batch = 1;
                output_shape.channel = 1;
                output_shape.height = 1;
                output_shape.width = static_cast<int>(_shape.at(0));
            }

            if (out_count == 0) {
                output_shape0 = output_shape;
                host_output_arr0.resize(_out_elements);
            }

            if (out_count == 1) {
                output_shape1 = output_shape;
                host_output_arr1.resize(_out_elements);
            }

            if (out_count == 2) {
                output_shape2 = output_shape;
                host_output_arr2.resize(_out_elements);
            }
            out_count++;
        }
        for (const auto& name : vec_output_names) output_names_ptrs.emplace_back(name.c_str());

        warm_up();

        // print log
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
        printf("\toutput3:  %d x %d x %d x %d\n", output_shape2.batch, output_shape2.channel, output_shape2.height,
               output_shape2.width);
    }

    void ORTBackend::warm_up() {
        std::fill(host_input_vec0.begin(), host_input_vec0.end(), 0);
        inference();
    }

    void ORTBackend::inference() {
        // input
        input_ort_values.clear();
        input_gpu_values_ptrs.clear();

        input_ort_values.emplace_back(Ort::Value::CreateTensor<float>(
            memory_info_cpu,
            const_cast<float *>(host_input_vec0.data()),
            host_input_vec0.size(),
            vec_input_shapes.at(0).data(),
            vec_input_shapes.at(0).size()
        ));

        if (in_count == 2) {
            input_ort_values.emplace_back(Ort::Value::CreateTensor<float>(
                memory_info_cpu,
                const_cast<float *>(host_input_vec1.data()),
                host_input_vec1.size(),
                vec_input_shapes.at(1).data(),
                vec_input_shapes.at(1).size()
            ));
        }

        for (auto & val : input_ort_values) {
            input_gpu_values_ptrs.emplace_back(& val);
        }

        // 推理
        auto output = session->Run(Ort::RunOptions{nullptr},
            input_names_ptrs.data(),
            *input_gpu_values_ptrs.data(),
            input_gpu_values_ptrs.size(),
            output_names_ptrs.data(),
            vec_output_names.size()
        );

        // 输出
        for (size_t i = 0; i < output.size(); i++) {
            auto& output_tensor = output.at(i);
            auto* gpu_output_ptr = output_tensor.GetTensorMutableData<float>();

            if (i == 0)
                std::memcpy(host_output_arr0.data(), gpu_output_ptr, vec_output_size.at(i) * sizeof(float));
            if (i == 1)
                std::memcpy(host_output_arr1.data(), gpu_output_ptr, vec_output_size.at(i) * sizeof(float));
            if (i == 2)
                std::memcpy(host_output_arr2.data(), gpu_output_ptr, vec_output_size.at(i) * sizeof(float));
        }
    }
}
