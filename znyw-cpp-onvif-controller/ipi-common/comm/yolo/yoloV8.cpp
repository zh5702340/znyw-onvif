//
// Created by qxx on 2025/11/15.
//

#include "yoloV8.h"

namespace YoloV8 {
    void YoloV8::init(const std::string &weight_file, const int class_num, const float conf, const float iou) {
        this->class_nums = class_num;
        this->conf_thresh = conf;
        this->iou_thresh = iou;

        backend = InterfaceBackend::create_backend();
        backend->load_model(weight_file);
    }

    void YoloV8::init(const char *weight_buf, const size_t buf_size, const int class_num, const float conf,
                      const float iou) {
        this->class_nums = class_num;
        this->conf_thresh = conf;
        this->iou_thresh = iou;

        backend = InterfaceBackend::create_backend();
        backend->load_model(weight_buf, buf_size);
    }

    void YoloV8::init_task() {
        resized_points.clear();
        ratio = 1.0;
        frame_height = 0;
        frame_widht = 0;
    }

    void YoloV8::pre_process(const cv::Mat &img) {
        const int new_shape = backend->input_shape0.height;
        frame_height = img.rows;
        frame_widht = img.cols;

        ratio = static_cast<float>(new_shape) / static_cast<float>(frame_height) >= static_cast<float>(new_shape) / static_cast<
                    float>(frame_widht)
                    ? static_cast<float>(new_shape) / static_cast<float>(frame_widht)
                    : static_cast<float>(new_shape) / static_cast<float>(frame_height);

        const int new_h = static_cast<int>(static_cast<float>(frame_height) * ratio);
        const int new_w = static_cast<int>(static_cast<float>(frame_widht) * ratio);

        int top = static_cast<int>(static_cast<float>(new_shape - new_h) / 2.0);
        int left = static_cast<int>(static_cast<float>(new_shape - new_w) / 2.0);
        int bottom = new_shape - new_h - top;
        int right = new_shape - new_w - left;

        resized_points.emplace_back(top);
        resized_points.emplace_back(left);
        resized_points.emplace_back(bottom);
        resized_points.emplace_back(right);

        cv::Mat dst;
        cv::resize(img, dst, cv::Size2i(new_w, new_h));
        cv::copyMakeBorder(dst, dst, top, bottom, left, right, cv::BORDER_CONSTANT,
                           cv::Scalar(114, 114, 114));

        cv::cvtColor(dst, dst, cv::COLOR_BGR2RGB);

        // hwc 2 chw
        for (int c = 0; c < backend->input_shape0.channel; c++) {
            for (int i = 0; i < backend->input_shape0.height; i++) {
                for (int j = 0; j < backend->input_shape0.width; j++) {
                    const float pix = dst.ptr<uchar>(i)[j * backend->input_shape0.channel + c];
                    backend->host_input_vec0[c * backend->input_shape0.height * backend->input_shape0.width + i * backend->
                                            input_shape0.width + j] =
                            static_cast<float>(pix / 255.0);
                }
            }
        }
    }

    void YoloV8::run_process() const {
        backend->inference();
        transpose();
    }

    void YoloV8::transpose() const {
        const size_t siz = backend->output_shape0.height * backend->output_shape0.width * backend->output_shape0.batch;
        std::vector<float> data0(siz);
        for (int b = 0; b < backend->output_shape0.batch; b++) {
            for (int h = 0; h < backend->output_shape0.height; h++) {
                for (int w = 0; w < backend->output_shape0.width; w++) {
                    const auto idx = b * backend->output_shape0.height * backend->output_shape0.width + h * backend->
                                     output_shape0.width + w;
                    const auto new_idx = b * backend->output_shape0.height * backend->output_shape0.width + w * backend
                                         ->output_shape0.height + h;
                    data0[new_idx] = backend->host_output_arr0[idx];
                }
            }
        }
        backend->host_output_arr0.swap(data0);
    }

    template<typename T>
    void YoloV8::box_check(std::vector<T> &outs) {
        for (auto & out: outs) {
            auto & box = out.box;

            if (box.point0.x <= 0) box.point0.x = 1;
            if (box.point1.x <= 0) box.point1.x = 1;
            if (box.point2.x <= 0) box.point2.x = 1;
            if (box.point3.x <= 0) box.point3.x = 1;

            if (box.point0.x >= frame_widht) box.point0.x = frame_widht - 1;
            if (box.point1.x >= frame_widht) box.point1.x = frame_widht - 1;
            if (box.point2.x >= frame_widht) box.point2.x = frame_widht - 1;
            if (box.point3.x >= frame_widht) box.point3.x = frame_widht - 1;

            if (box.point0.y <= 0) box.point0.y = 1;
            if (box.point1.y <= 0) box.point1.y = 1;
            if (box.point2.y <= 0) box.point2.y = 1;
            if (box.point3.y <= 0) box.point3.y = 1;

            if (box.point0.y >= frame_height) box.point0.y = frame_height - 1;
            if (box.point1.y >= frame_height) box.point1.y = frame_height - 1;
            if (box.point2.y >= frame_height) box.point2.y = frame_height - 1;
            if (box.point3.y >= frame_height) box.point3.y = frame_height - 1;

            box.w = box.point1.x - box.point0.x;
            box.h = box.point2.y - box.point0.y;
            box.area = box.w * box.h;
        }
    }

    void YoloV8Det::post_process(std::vector<stYoloDetOut> &final_out_bboxes) {
        final_out_bboxes.clear();
        out_bboxes.clear();
        //           b  h              w
        // 原来为    [b, xyhw+classes, 8400]
        //         b    w    h
        // transpose [b, 8400, xyhw+classes]
        for (int b = 0; b < backend->output_shape0.batch; b++) {
            for (int h = 0; h < backend->output_shape0.width; h++) {
                constexpr int k = 4;

                float max_score = FLT_MIN;
                int class_id = -1;
                stYoloDetOut bbox;

                const auto row_idx = b * backend->output_shape0.width * backend->output_shape0.height + h * backend->
                                     output_shape0.height;

                for (int w = k; w < backend->output_shape0.height; w++) {
                    // auto idx = b * output_shape0.width * output_shape0.height + h * output_shape0.height + w;
                    const auto idx = row_idx + w;
                    const float score = backend->host_output_arr0[idx];

                    if (score < conf_thresh) continue;

                    if (score > max_score) {
                        class_id = w - k;
                        max_score = score;

                        const auto _x = backend->host_output_arr0[row_idx];
                        const auto _y = backend->host_output_arr0[row_idx + 1];
                        const auto _h = backend->host_output_arr0[row_idx + 3];
                        const auto _w = backend->host_output_arr0[row_idx + 2];

                        bbox.box.point0.x = static_cast<int>(_x - _w * .5f);
                        bbox.box.point0.y = static_cast<int>(_y - _h * .5f);
                        bbox.box.point1.x = static_cast<int>(_x + _w * .5f);
                        bbox.box.point1.y = static_cast<int>(_y - _h * .5f);
                        bbox.box.point2.x = static_cast<int>(_x + _w * .5f);
                        bbox.box.point2.y = static_cast<int>(_y + _h * .5f);
                        bbox.box.point3.x = static_cast<int>(_x - _w * .5f);
                        bbox.box.point3.y = static_cast<int>(_y + _h * .5f);
                    }
                }

                if (class_id != -1) {
                    bbox.classId = class_id;
                    bbox.score = max_score;
                    bbox.box.w = bbox.box.point1.x - bbox.box.point0.x;
                    bbox.box.h = bbox.box.point3.y - bbox.box.point0.y;
                    out_bboxes.emplace_back(bbox);
                }
            }
        }

        // nms
        nms(out_bboxes, final_out_bboxes);

        // to real bbox
        const int top = resized_points.at(0);
        const int left = resized_points.at(1);
        // int bottom = resized_points.at(2);
        // int right = resized_points.at(3);

        for (auto &out: final_out_bboxes) {
            out.box.point0.x = static_cast<int>(static_cast<float>(out.box.point0.x - left) / ratio);
            out.box.point1.x = static_cast<int>(static_cast<float>(out.box.point1.x - left) / ratio);
            out.box.point2.x = static_cast<int>(static_cast<float>(out.box.point2.x - left) / ratio);
            out.box.point3.x = static_cast<int>(static_cast<float>(out.box.point3.x - left) / ratio);

            out.box.point0.y = static_cast<int>(static_cast<float>(out.box.point0.y - top) / ratio);
            out.box.point1.y = static_cast<int>(static_cast<float>(out.box.point1.y - top) / ratio);
            out.box.point2.y = static_cast<int>(static_cast<float>(out.box.point2.y - top) / ratio);
            out.box.point3.y = static_cast<int>(static_cast<float>(out.box.point3.y - top) / ratio);

            out.box.w = out.box.point2.x - out.box.point0.x;
            out.box.h = out.box.point3.y - out.box.point0.y;
            out.box.area = static_cast<float>(out.box.w * out.box.h);
        }
        box_check(final_out_bboxes);
    }

    void YoloV8Pose::post_process(std::vector<stYoloPoseOut> &final_out_bboxes) {
        point_num = (backend->output_shape0.width - 6) / 3;

        final_out_bboxes.clear();
        out_bboxes.clear();
        constexpr int k = 4;
        // 批量处理 pose
        // 原来 [1, 72, 8400]
        // 改为 [1, 8400, 72] 72 = 4+2+22*3 (xywh+类别数*置信度+点数*3) -> 点数*3 = (x, y, 置信度)
        // 4 = rect 的 xywh
        // 2 = 2类 （rect 的 xywh的置信度）
        // 点数*3 = (pt.x, pt.y, pt 置信度)

        // 第一次，只判断 rect 的置信度，然后做 nms，最后再加入 points
        for (int b = 0; b < backend->output_shape0.batch; b++) {
            for (int h = 0; h < backend->output_shape0.width; h++) {
                float max_score = FLT_MIN;
                int class_id = -1;
                stYoloPoseOut bbox;

                const auto row_idx = b * backend->output_shape0.width * backend->output_shape0.height + h * backend->
                                     output_shape0.height;
                for (int x = 0; x < class_nums; x++) {
                    const auto idx = row_idx + x + k;
                    const float score = backend->host_output_arr0[idx];
                    if (score < conf_thresh) continue;

                    if (score > max_score) {
                        class_id = x;
                        max_score = score;

                        const auto _x = backend->host_output_arr0[row_idx];
                        const auto _y = backend->host_output_arr0[row_idx + 1];
                        const auto _h = backend->host_output_arr0[row_idx + 3];
                        const auto _w = backend->host_output_arr0[row_idx + 2];

                        bbox.box.point0.x = static_cast<int>(_x - _w * .5f);
                        bbox.box.point0.y = static_cast<int>(_y - _h * .5f);
                        bbox.box.point1.x = static_cast<int>(_x + _w * .5f);
                        bbox.box.point1.y = static_cast<int>(_y - _h * .5f);
                        bbox.box.point2.x = static_cast<int>(_x + _w * .5f);
                        bbox.box.point2.y = static_cast<int>(_y + _h * .5f);
                        bbox.box.point3.x = static_cast<int>(_x - _w * .5f);
                        bbox.box.point3.y = static_cast<int>(_y + _h * .5f);
                    }
                }

                if (class_id != -1) {
                    bbox.row_id = row_idx;
                    bbox.classId = class_id;
                    bbox.score = max_score;
                    bbox.box.w = bbox.box.point1.x - bbox.box.point0.x;
                    bbox.box.h = bbox.box.point3.y - bbox.box.point0.y;
                    out_bboxes.emplace_back(bbox);
                }
            }
        }

        // nms
        nms(out_bboxes, final_out_bboxes);

        // 添加 points && to real
        const int top = resized_points.at(0);
        const int left = resized_points.at(1);

        for (auto &bbox: final_out_bboxes) {
            bbox.box.point0.x = static_cast<int>(static_cast<float>(bbox.box.point0.x - left) / ratio);
            bbox.box.point1.x = static_cast<int>(static_cast<float>(bbox.box.point1.x - left) / ratio);
            bbox.box.point2.x = static_cast<int>(static_cast<float>(bbox.box.point2.x - left) / ratio);
            bbox.box.point3.x = static_cast<int>(static_cast<float>(bbox.box.point3.x - left) / ratio);

            bbox.box.point0.y = static_cast<int>(static_cast<float>(bbox.box.point0.y - top) / ratio);
            bbox.box.point1.y = static_cast<int>(static_cast<float>(bbox.box.point1.y - top) / ratio);
            bbox.box.point2.y = static_cast<int>(static_cast<float>(bbox.box.point2.y - top) / ratio);
            bbox.box.point3.y = static_cast<int>(static_cast<float>(bbox.box.point3.y - top) / ratio);

            bbox.box.w = bbox.box.point2.x - bbox.box.point0.x;
            bbox.box.h = bbox.box.point3.y - bbox.box.point0.y;
            bbox.box.area = static_cast<float>(bbox.box.w * bbox.box.h);

            const auto &row_idx = bbox.row_id;
            for (int i = k + class_nums; i < backend->output_shape0.height;) {
                auto pts = stYoloPosePoints();

                pts.x = static_cast<int>((backend->host_output_arr0.at(row_idx + i) - static_cast<float>(left)) /
                                         ratio);
                pts.y = static_cast<int>((backend->host_output_arr0.at(row_idx + i + 1) - static_cast<float>(top)) /
                                         ratio);

                pts.score = backend->host_output_arr0.at(row_idx + i + 2);
                bbox.points.emplace_back(pts);
                i = i + 3;
            }
        }
        box_check(final_out_bboxes);
    }

    void YoloV8Seg::sigmoid(cv::Mat &src) {
        CV_Assert(src.type() == CV_32F || src.type() == CV_64F);
        // 步骤1: src = exp(-src)
        cv::exp(-src, src); // 计算 exp(-x)，结果写回 src
        // 步骤2: src = src + 1
        src += 1.0; // 变成 1 + exp(-x)
        // 步骤3: src = 1 / src
        cv::divide(1.0, src, src); // 计算 1 / (1 + exp(-x))，写回 src
    }

    void YoloV8Seg::post_process(std::vector<stYoloSegOut> &final_out_bboxes) {
        int nm = 32;
        int mask_size = static_cast<int>(std::sqrt(backend->host_output_arr1.size() / nm));

        cv::Mat protos(nm, mask_size * mask_size, CV_32F, backend->host_output_arr1.data());

        int k = 4;
        final_out_bboxes.clear();
        out_bboxes.clear();

        /**
         *  原来
         *  out0： 1 x 1 x 48 x 8400
         *  out1： 1 x 32 x 160 x 160
         *  修改
         *  out0： 1 x 1 x 8400 x 48
         *  48 = xywh + classes + 32 = 4 + 12 + 32(maskin)
         *
         * protos:  (32, 160, 160)
         * protos:  (32, 25600)
         * masks_in (1, 32)
         * masks (1, 160, 160)
         ***/

        // 先跑一遍 score，剔除掉大部分
        for (int b = 0; b < backend->output_shape0.batch; b++) {
            for (int h = 0; h < backend->output_shape0.width; h++) {
                float max_score = FLT_MIN;
                int class_id = -1;
                stYoloSegOut bbox;

                auto row_idx = b * backend->output_shape0.width * backend->output_shape0.height + h * backend->
                               output_shape0.height;


                for (int x = 0; x < class_nums; x++) {
                    auto idx = row_idx + x + k;
                    float score = backend->host_output_arr0[idx];
                    if (score < conf_thresh) continue;

                    if (score > max_score) {
                        class_id = x;
                        max_score = score;

                        auto _x = backend->host_output_arr0[row_idx];
                        auto _y = backend->host_output_arr0[row_idx + 1];
                        auto _h = backend->host_output_arr0[row_idx + 3];
                        auto _w = backend->host_output_arr0[row_idx + 2];

                        bbox.box.point0.x = static_cast<int>(_x - _w * .5f);
                        bbox.box.point0.y = static_cast<int>(_y - _h * .5f);
                        bbox.box.point1.x = static_cast<int>(_x + _w * .5f);
                        bbox.box.point1.y = static_cast<int>(_y - _h * .5f);
                        bbox.box.point2.x = static_cast<int>(_x + _w * .5f);
                        bbox.box.point2.y = static_cast<int>(_y + _h * .5f);
                        bbox.box.point3.x = static_cast<int>(_x - _w * .5f);
                        bbox.box.point3.y = static_cast<int>(_y + _h * .5f);
                    }

                    if (class_id != -1) {
                        bbox.row_id = row_idx;
                        bbox.classId = class_id;
                        bbox.score = max_score;
                        bbox.box.w = bbox.box.point1.x - bbox.box.point0.x;
                        bbox.box.h = bbox.box.point3.y - bbox.box.point0.y;
                        out_bboxes.emplace_back(bbox);
                    }
                }
            }
        }

        // nms
        nms(out_bboxes, final_out_bboxes);

        // 计算 segment 并且坐标还原
        int top = resized_points.at(0);
        int left = resized_points.at(1);
        for (auto &bbox: final_out_bboxes) {
            int x = static_cast<int>(bbox.box.point0.x / 4.0);
            int y = static_cast<int>(bbox.box.point0.y / 4.0);
            int w = static_cast<int>(bbox.box.w / 4.0);
            int h = static_cast<int>(bbox.box.h / 4.0);
            auto rect = cv::Rect(x, y, w, h);

            // 计算 mask
            int32_t maskin_idx = bbox.row_id + k + class_nums;
            // maskin 是浅拷贝，不可做其他修改等操作，用完就释放
            cv::Mat maskin(1, 32, CV_32F, backend->host_output_arr0.data() + maskin_idx);
            cv::Mat _mask = cv::Mat::zeros(mask_size, mask_size, CV_8UC1);
            _mask(rect) = 255;
            cv::Mat D = maskin * protos;
            maskin.release();
            sigmoid(D);
            D = D.reshape(0, mask_size);
            D.setTo(0, _mask == 0);
            cv::resize(D, D, cv::Size(backend->input_shape0.width, backend->input_shape0.height), cv::INTER_LINEAR);

            // 计算 segment
            cv::Mat mask_seg;
            cv::threshold(D, mask_seg, 0.5, 255, cv::THRESH_BINARY);
            cv::findNonZero(mask_seg, bbox.segment);
            for (auto &pt: bbox.segment) {
                pt.x = static_cast<int>(static_cast<float>(pt.x - left) / ratio);
                pt.y = static_cast<int>(static_cast<float>(pt.y - top) / ratio);
            }

            // 坐标还原
            bbox.box.point0.x = static_cast<int>(static_cast<float>(bbox.box.point0.x - left) / ratio);
            bbox.box.point1.x = static_cast<int>(static_cast<float>(bbox.box.point1.x - left) / ratio);
            bbox.box.point2.x = static_cast<int>(static_cast<float>(bbox.box.point2.x - left) / ratio);
            bbox.box.point3.x = static_cast<int>(static_cast<float>(bbox.box.point3.x - left) / ratio);

            bbox.box.point0.y = static_cast<int>(static_cast<float>(bbox.box.point0.y - top) / ratio);
            bbox.box.point1.y = static_cast<int>(static_cast<float>(bbox.box.point1.y - top) / ratio);
            bbox.box.point2.y = static_cast<int>(static_cast<float>(bbox.box.point2.y - top) / ratio);
            bbox.box.point3.y = static_cast<int>(static_cast<float>(bbox.box.point3.y - top) / ratio);

            bbox.box.w = bbox.box.point2.x - bbox.box.point0.x;
            bbox.box.h = bbox.box.point3.y - bbox.box.point0.y;
            bbox.box.area = static_cast<float>(bbox.box.w * bbox.box.h);
        }
        box_check(final_out_bboxes);
    }

    void YoloV8Obb::post_process(std::vector<stYoloObbOut> &final_out_bboxes) {
        final_out_bboxes.clear();
        out_bboxes.clear();

        /**
         *  out0: 1 x 1 x 7 x 8400
         *  修改
         *  out0: 1 x 1 x 8400 x 7
         *  7 = xywh + classes + angle = 4 + 2 + 1
         *
         ***/
        for (int b = 0; b < backend->output_shape0.batch; b++) {
            for (int h = 0; h < backend->output_shape0.width; h++) {
                float max_score = FLT_MIN;
                int class_id = -1;
                stYoloObbOut bbox;

                const auto row_idx = b * backend->output_shape0.width * backend->output_shape0.height + h * backend->
                                     output_shape0.height;

                for (int x = 0; x < class_nums; x++) {
                    constexpr int k = 4;
                    const auto idx = row_idx + x + k;
                    const float score = backend->host_output_arr0[idx];
                    if (score < conf_thresh) continue;

                    if (score > max_score) {
                        class_id = x;
                        max_score = score;
                        const int angel_id = row_idx + k + class_nums;
                        const float angel = backend->host_output_arr0[angel_id];

                        const auto _x = backend->host_output_arr0[row_idx];
                        const auto _y = backend->host_output_arr0[row_idx + 1];
                        const auto _w = backend->host_output_arr0[row_idx + 2];
                        const auto _h = backend->host_output_arr0[row_idx + 3];

                        // 在 obb 中 ，w 和 h 是可以互换的。 see https://blog.csdn.net/m0_64913373/article/details/142663361
                        if (_w > _h) {
                            bbox.box.point0.x = static_cast<int>(_x - _w * .5f);
                            bbox.box.point0.y = static_cast<int>(_y - _h * .5f);
                            bbox.box.point1.x = static_cast<int>(_x + _w * .5f);
                            bbox.box.point1.y = static_cast<int>(_y - _h * .5f);
                            bbox.box.point2.x = static_cast<int>(_x + _w * .5f);
                            bbox.box.point2.y = static_cast<int>(_y + _h * .5f);
                            bbox.box.point3.x = static_cast<int>(_x - _w * .5f);
                            bbox.box.point3.y = static_cast<int>(_y + _h * .5f);
                            bbox.angle = angel;
                        } else {
                            bbox.box.point0.x = static_cast<int>(_x - _h * .5f);
                            bbox.box.point0.y = static_cast<int>(_y - _w * .5f);
                            bbox.box.point1.x = static_cast<int>(_x + _h * .5f);
                            bbox.box.point1.y = static_cast<int>(_y - _w * .5f);
                            bbox.box.point2.x = static_cast<int>(_x + _h * .5f);
                            bbox.box.point2.y = static_cast<int>(_y + _w * .5f);
                            bbox.box.point3.x = static_cast<int>(_x - _h * .5f);
                            bbox.box.point3.y = static_cast<int>(_y + _w * .5f);
                            bbox.angle = -angel;
                        }
                    }
                }

                if (class_id != -1) {
                    bbox.classId = class_id;
                    bbox.score = max_score;
                    bbox.box.w = bbox.box.point1.x - bbox.box.point0.x;
                    bbox.box.h = bbox.box.point3.y - bbox.box.point0.y;
                    out_bboxes.emplace_back(bbox);
                }
            }
        }

        // nms
        nms(out_bboxes, final_out_bboxes);

        // angle 转换，坐标转换
        const int top = resized_points.at(0);
        const int left = resized_points.at(1);
        for (auto &bbox: final_out_bboxes) {
            bbox.box.point0.x = static_cast<int>(static_cast<float>(bbox.box.point0.x - left) / ratio);
            bbox.box.point1.x = static_cast<int>(static_cast<float>(bbox.box.point1.x - left) / ratio);
            bbox.box.point2.x = static_cast<int>(static_cast<float>(bbox.box.point2.x - left) / ratio);
            bbox.box.point3.x = static_cast<int>(static_cast<float>(bbox.box.point3.x - left) / ratio);

            bbox.box.point0.y = static_cast<int>(static_cast<float>(bbox.box.point0.y - top) / ratio);
            bbox.box.point1.y = static_cast<int>(static_cast<float>(bbox.box.point1.y - top) / ratio);
            bbox.box.point2.y = static_cast<int>(static_cast<float>(bbox.box.point2.y - top) / ratio);
            bbox.box.point3.y = static_cast<int>(static_cast<float>(bbox.box.point3.y - top) / ratio);

            bbox.box.w = bbox.box.point2.x - bbox.box.point0.x;
            bbox.box.h = bbox.box.point3.y - bbox.box.point0.y;
            bbox.box.area = static_cast<float>(bbox.box.w * bbox.box.h);
        }
        box_check(final_out_bboxes);
    }
}
