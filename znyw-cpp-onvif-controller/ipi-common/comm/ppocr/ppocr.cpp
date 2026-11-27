//
// Created by qxx on 2025/11/15.
//

#include "ppocr.h"
#include <fstream>

namespace PPocr {
    void RecPPocr::init(const std::string &weight_file, const std::string &label_file) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(weight_file);
        init_labels(label_file);
    }

    void RecPPocr::init(const char *weight_buf, const size_t buf_size, const char *label_buf,
                        const size_t label_buf_size) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(weight_buf, buf_size);
        init_labels(label_buf, label_buf_size);
    }

    void RecPPocr::process(const cv::Mat &src, std::vector<std::string> &outs) {
        init_task();
        pre_process(src);
        run_process();
        rec_argmax();
        rec_get_char(outs);
    }

    void RecPPocr::init_labels(const std::string &label_file) {
        labels.clear();
        std::ifstream file(label_file);
        std::string line;
        while (std::getline(file, line)) {
            labels.emplace_back(line);
        }
        file.close();
    }

    void RecPPocr::init_labels(const char *buf, const size_t len) {
        const std::string content(buf, len);
        std::istringstream stream(content);
        std::string line;
        while (std::getline(stream, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back(); // 处理 Windows 换行 \r\n
            }
            labels.emplace_back(line);
        }
    }

    void RecPPocr::init_task() {
        vec_out_char_idx.clear();
    }

    void RecPPocr::pre_process(const cv::Mat &src) const {
        const int new_h = backend->input_shape0.height;

        const auto ratio = static_cast<float>(new_h) / static_cast<float>(src.rows);

        int new_w = static_cast<int>(static_cast<float>(src.cols) * ratio);
        if (new_w > backend->input_shape0.width) new_w = backend->input_shape0.width;

        constexpr int top = 0;
        constexpr int left = 0;
        constexpr int bottom = 0;
        const int right = backend->input_shape0.width - new_w - left;

        cv::Mat dst;
        cv::resize(src, dst, cv::Size2i(new_w, new_h));
        cv::copyMakeBorder(dst, dst, top, bottom, left, right, cv::BORDER_CONSTANT,
                           cv::Scalar(114, 114, 114));
        cv::cvtColor(dst, dst, cv::COLOR_BGR2RGB);

        // 确保输入是连续的
        cv::Mat mat_contiguous;
        if (dst.isContinuous()) mat_contiguous = dst;
        else mat_contiguous = dst.clone();

        // hwc 2 chw
        for (int c = 0; c < backend->input_shape0.channel; c++) {
            for (int i = 0; i < backend->input_shape0.height; i++) {
                for (int j = 0; j < backend->input_shape0.width; j++) {
                    const float pix = mat_contiguous.ptr<uchar>(i)[j * backend->input_shape0.channel + c];
                    backend->host_input_vec0[c * backend->input_shape0.height * backend->input_shape0.width +
                                            i * backend->input_shape0.width + j] = static_cast<float>(
                        (pix / 255.0 - .5) / .5);
                }
            }
        }
    }

    void RecPPocr::run_process() const {
        backend->inference();
    }

    void RecPPocr::rec_argmax() {
        for (int h = 0; h < backend->output_shape0.height; h++) {
            int char_idx = 0;
            float max_char_score = 0.0;

            for (int w = 0; w < backend->output_shape0.width; w++) {
                const auto idx = h * backend->output_shape0.width + w;
                const auto score = backend->host_output_arr0.at(idx);

                if (w == 0) {
                    char_idx = 0;
                    max_char_score = score;
                    continue;
                }

                if (score > max_char_score) {
                    max_char_score = score;
                    char_idx = w;
                }
            }
            vec_out_char_idx.emplace_back(char_idx);
        }
    }

    void RecPPocr::rec_get_char(std::vector<std::string> &outs) const {
        int prev_idx = 0;

        for (const int char_idx: vec_out_char_idx) {
            if (char_idx == 0) {
                prev_idx = 0;
                continue;
            }

            // 连续 2 个都是同一个字的，pass
            if (char_idx == prev_idx) {
                continue;
            }

            prev_idx = char_idx;
            outs.emplace_back(labels.at(char_idx - 1));
        }
    }
}
