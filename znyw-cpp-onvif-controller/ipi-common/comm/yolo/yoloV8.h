//
// Created by qxx on 2025/11/15.
//

#ifndef CPP_IPI_INFERENCE_YOLO_H
#define CPP_IPI_INFERENCE_YOLO_H

#pragma once

#include "interface_backend.h"
// #include "ipi_comm.h"


struct stRectBox {
    cv::Point2i point0;
    cv::Point2i point1;
    cv::Point2i point2;
    cv::Point2i point3;
    int w{};
    int h{};
    float area{};
};

struct stYoloObbOut {
    stRectBox box;
    float score{};
    int classId{};
    float angle{};
};

struct stYoloPosePoints {
    int x;
    int y;
    float score;
};

struct stYoloPoseOut {
    stRectBox box;
    std::vector<stYoloPosePoints> points;
    float score;
    int classId;
    int32_t row_id;
};

struct stYoloSegOut {
    int parent_id = -1;
    bool is_ignore = false; // 当为 lcd 或 digit 时，作为“母体”，将分解出新的 文本行 segout，同时忽略母体
    stRectBox box;
    stRectBox parent_box;
    float score{};
    int classId{};
    int32_t row_id;
    std::vector<cv::Point> segment;
    std::string seg_title;

    std::string unit; // 单位
    std::string res; // 状态、读数；读数转换为字符串

    // stItemAttrib attrib;
};

struct stYoloDetOut {
    int id = -1;
    bool is_ignore = false;
    stRectBox box;
    float score{};
    int classId{};
    std::string title;

    std::vector<stYoloSegOut> vec_seg;
    // std::vector<stResponseItem> vec_param_items;
};

namespace YoloV8 {
    class YoloV8 {
    public:
        YoloV8() = default;

        virtual ~YoloV8() = default;

        void init(const std::string &weight_file, int class_num, float conf, float iou);

        void init(const char *weight_buf, size_t buf_size, int class_num, float conf, float iou);

        template<typename T>
        void process(cv::Mat &frame, std::vector<T> &outs) {
            init_task();
            pre_process(frame);
            run_process();
            post_process(outs);

        };

    protected:
        int class_nums = 0;
        float conf_thresh = 0.3;
        float iou_thresh = 0.7;

        std::vector<int> resized_points;
        float ratio = 1.0;

        int frame_widht = 0;
        int frame_height = 0;

        std::unique_ptr<InterfaceBackend::InterfaceBackend> backend;

    protected:
        virtual void post_process(std::vector<stYoloPoseOut> &outs) {
        };

        virtual void post_process(std::vector<stYoloDetOut> &outs) {
        };

        virtual void post_process(std::vector<stYoloSegOut> &outs) {
        };

        virtual void post_process(std::vector<stYoloObbOut> &outs) {
        };

        void init_task();

        void pre_process(const cv::Mat &img);

        void run_process() const;

        void transpose() const;

        template<typename T>
        void box_check(std::vector<T> &outs);

        template<typename T>
        float iou(T &box1, T &box2) {
            const int x0 = std::max(box1.box.point0.x, box2.box.point0.x);
            const int y0 = std::max(box1.box.point0.y, box2.box.point0.y);
            const int x1 = std::min(box1.box.point2.x, box2.box.point2.x);
            const int y1 = std::min(box1.box.point2.y, box2.box.point2.y);

            const int w = std::max(0, x1 - x0 + 1);
            const int h = std::max(0, y1 - y0 + 1);
            const auto over_area = static_cast<float>(w * h);
            const float union_area = static_cast<float>(box1.box.w) * static_cast<float>(box1.box.h) +
                                     static_cast<float>(box2.box.w) * static_cast<float>(box2.box.h);
            return over_area / (union_area - over_area);
        }

        template<typename T>
        void nms(std::vector<T> &outs, std::vector<T> &res_outs) {
            std::sort(outs.begin(), outs.end(), [](T &a, T &b) { return a.score > b.score; });

            while (!outs.empty()) {
                res_outs.emplace_back(outs.at(0));
                int idx = 1;
                while (idx < outs.size()) {
                    const float iou_value = iou(outs.at(0), outs.at(idx));
                    if (iou_value >= iou_thresh) {
                        outs.erase(outs.begin() + idx);
                    } else {
                        ++idx;
                    }
                }
                outs.erase(outs.begin());
            }
        }
    };

    class YoloV8Det final : public YoloV8 {
    protected:
        std::vector<stYoloDetOut> out_bboxes;

        void post_process(std::vector<stYoloDetOut> &final_out_bboxes) override;
    };

    class YoloV8Pose final : public YoloV8 {
    protected:
        int point_num = 0;

        std::vector<stYoloPoseOut> out_bboxes;

        void post_process(std::vector<stYoloPoseOut> &final_out_bboxes) override;
    };

    class YoloV8Seg final : public YoloV8 {
    protected:
        static void sigmoid(cv::Mat &src);

        std::vector<stYoloSegOut> out_bboxes;

        void post_process(std::vector<stYoloSegOut> &final_out_bboxes) override;
    };

    class YoloV8Obb final : public YoloV8 {
    protected:
        std::vector<stYoloObbOut> out_bboxes;

        void post_process(std::vector<stYoloObbOut> &final_out_bboxes) override;
    };
}

#endif //CPP_IPI_INFERENCE_YOLO_H
