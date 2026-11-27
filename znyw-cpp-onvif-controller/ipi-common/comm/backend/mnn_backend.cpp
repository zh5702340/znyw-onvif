//
// Created by qxx on 2025/11/15.
//

#include "mnn_backend.h"
#include <iostream>

namespace InterfaceBackend {
    void MNNBackend::load_model(const std::string &weight_file) {
        ScheduleConfig config;
        config.numThread = numThread;
        config.type = MNN_FORWARD_AUTO;

        runtimeInfo = Interpreter::createRuntime({config});
        net.reset(Interpreter::createFromFile(weight_file.c_str()));
        session = net->createSession(config, runtimeInfo);

        init_in_out();
    }

    void MNNBackend::load_model(const char *buf, const size_t buf_size) {
        ScheduleConfig config;
        config.type = MNN_FORWARD_AUTO;
        config.numThread = numThread;

        runtimeInfo = Interpreter::createRuntime({config});
        net.reset(Interpreter::createFromBuffer(buf, buf_size));
        session = net->createSession(config, runtimeInfo);

        init_in_out();
    }

    void MNNBackend::init_in_out() {
        // input
        auto in = net->getSessionInputAll(session);

        for (auto &it: in) {

            auto & input = it.second;
            auto shape_count = input->shape().size();
            stInput input_shape{};

            if (shape_count == 4) {
                input_shape.batch = input->shape().at(0);
                input_shape.channel = input->shape().at(1);
                input_shape.height = input->shape().at(2);
                input_shape.width = input->shape().at(3);
            } else if (shape_count == 3) {
                input_shape.batch = input->shape().at(0);
                input_shape.channel = 1;
                input_shape.height = input->shape().at(1);
                input_shape.width = input->shape().at(2);
            } else if (shape_count == 2) {
                input_shape.batch = 1;
                input_shape.channel = 1;
                input_shape.height = input->shape().at(0);
                input_shape.width = input->shape().at(1);
            }


            if (in_count == 0) {
                input0 = input;
                input_shape0 = input_shape;
                host_input_vec0.resize(input_shape0.batch * input_shape0.channel * input_shape0.height * input_shape0.width);
                memset(host_input_vec0.data(), 0, host_input_vec0.size() * sizeof(float));
            }

            if (in_count == 1) {
                input1 = input;
                input_shape1 = input_shape;
                host_input_vec1.resize(input_shape1.batch * input_shape1.channel * input_shape1.height * input_shape1.width);
                memset(host_input_vec1.data(), 0, host_input_vec1.size() * sizeof(float));
            }

            in_count++;
        }

        // output
        const auto out = net->getSessionOutputAll(session);

        for (auto &it: out) {
            stOutput output_shape{};
            auto & output = it.second;
            auto shape_count = output->shape().size();

            if (shape_count == 4) {
                output_shape.batch = output->shape().at(0);
                output_shape.channel = output->shape().at(1);
                output_shape.height = output->shape().at(2);
                output_shape.width = output->shape().at(3);
            } else if (shape_count == 3) {
                output_shape.batch = output->shape().at(0);
                output_shape.channel = 1;
                output_shape.height = output->shape().at(1);
                output_shape.width = output->shape().at(2);
            } else if (shape_count == 2) {
                output_shape.batch = output->shape().at(0);
                output_shape.channel = 1;
                output_shape.height = 1;
                output_shape.width = output->shape().at(1);
            } else if (shape_count == 1) {
                output_shape.batch = 1;
                output_shape.channel = 1;
                output_shape.height = 1;
                output_shape.width = output->shape().at(0);
            }

            if (out_count == 0) {
                output0 = output;
                output_shape0 = output_shape;
                host_output_vec0 = Tensor::create<float>(output0->shape(), nullptr, output0->getDimensionType());
            }

            if (out_count == 1) {
                output1 = output;
                output_shape1 = output_shape;
                host_output_vec1 = Tensor::create<float>(output1->shape(), nullptr, output1->getDimensionType());
            }

            if (out_count == 2) {
                output2 = output;
                output_shape2 = output_shape;
                host_output_vec2 = Tensor::create<float>(output2->shape(), nullptr, output2->getDimensionType());
            }

            out_count++;
        }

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

    void MNNBackend::inference() {
        input0->copyFromHostTensor(Tensor::create<float>(input0->shape(), &host_input_vec0[0], Tensor::CAFFE));
        if (in_count > 1)
            input1->copyFromHostTensor(Tensor::create<float>(input1->shape(), &host_input_vec1[0], Tensor::CAFFE));

        if (const auto errcode = net->runSession(session); errcode != 0)
            std::cout << "det errcode:  " << errcode << std::endl;

        int count = 0;
        const auto out = net->getSessionOutputAll(session);
        for (auto &it: out) {
            if (count == 0) {
                // output0
                output0 = it.second;
                output0->copyToHostTensor(host_output_vec0);
                const auto *data_ptr = host_output_vec0->host<float>();
                const auto data_ptr_size = host_output_vec0->elementSize();
                host_output_arr0.resize(data_ptr_size);
                std::memcpy(host_output_arr0.data(), data_ptr, data_ptr_size * sizeof(float));
            }

            if (count == 1) {
                // output1
                output1 = it.second;
                output1->copyToHostTensor(host_output_vec1);
                const auto *data_ptr = host_output_vec1->host<float>();
                const auto data_ptr_size = host_output_vec1->elementSize();
                host_output_arr1.resize(data_ptr_size);
                std::memcpy(host_output_arr1.data(), data_ptr, data_ptr_size * sizeof(float));
            }

            if (count == 2) {
                // output2
                output2 = it.second;
                output2->copyToHostTensor(host_output_vec2);
                const auto *data_ptr = host_output_vec2->host<float>();
                const auto data_ptr_size = host_output_vec2->elementSize();
                host_output_arr2.resize(data_ptr_size);
                std::memcpy(host_output_arr2.data(), data_ptr, data_ptr_size * sizeof(float));
            }
            count++;
        }
    }

    void MNNBackend::warm_up() {
        inference();
        printf("warm_up donw ..\n");
    }
}
