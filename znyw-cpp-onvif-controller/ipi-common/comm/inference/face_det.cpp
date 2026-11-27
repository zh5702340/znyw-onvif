//
// Created by qxx on 2026/1/8.
//

#include "face_det.h"

#include <fstream>
#include <numeric>
#include <set>


namespace FaceDet {
    void FaceDet::init(const char *buf, const size_t buf_size, const char *buf_prior, const size_t buf_prior_size) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(buf, buf_size);

        std::memcpy(prior_data, buf_prior, buf_prior_size);
        mat_arcface_src = cv::Mat(5, 2, CV_32FC1, arcface_src);

        init_out_seq();
    }

    void FaceDet::init(const std::string &bin_file, const std::string &prior_file) {
        backend = InterfaceBackend::create_backend();
        backend->load_model(bin_file);

        std::ifstream infile(prior_file, std::ios::in | std::ios::binary);
        std::vector<char> buf_prior;

        infile.seekg(0, std::ios::end);
        auto buf_prior_size = infile.tellg();
        infile.seekg(0, std::ios::beg);

        buf_prior.resize(buf_prior_size);
        infile.read(buf_prior.data(), buf_prior_size);

        std::memcpy(prior_data, buf_prior.data(), buf_prior_size);
        mat_arcface_src = cv::Mat(5, 2, CV_32FC1, arcface_src);

        init_out_seq();
    }

    void FaceDet::init_out_seq() {
        // mnn out 的顺序为 conf landms loc
        // trt out 的顺序为 loc conf landms
        if (backend->output_shape0.width == 2) {
            conf = &backend->host_output_arr0;
            conf_shape = &backend->output_shape0;
            landms = &backend->host_output_arr1;
            landms_shape = &backend->output_shape1;
            loc = &backend->host_output_arr2;
            loc_shape = &backend->output_shape2;
        } else {
            loc = &backend->host_output_arr0;
            loc_shape = &backend->output_shape0;
            conf = &backend->host_output_arr1;
            conf_shape = &backend->output_shape1;
            landms = &backend->host_output_arr2;
            landms_shape = &backend->output_shape2;
        }
    }

    void FaceDet::check_boxes(const cv::Mat &src, std::vector<std::vector<float>> &boxes) {
        const auto src_w = static_cast<float>(src.cols);
        const auto src_h = static_cast<float>(src.rows);

        for (auto & box : boxes) {
            if (box.at(0) <= 0) box.at(0) = 0;
            if (box.at(0) >= src_w) box.at(0) = src_w - 1;
            if (box.at(2) <= 0) box.at(2) = 0;
            if (box.at(2) >= src_w) box.at(2) = src_w - 1;

            if (box.at(1) <= 0) box.at(1) = 0;
            if (box.at(1) >= src_h) box.at(1) = src_h - 1;
            if (box.at(3) <= 0) box.at(3) = 0;
            if (box.at(3) >= src_h) box.at(3) = src_h - 1;
        }
    }

    std::vector<DetFaceInfo> FaceDet::process(cv::Mat &src) {
        std::vector<DetFaceInfo> face_infos;

        // normalize
        const auto image = src.clone();
        pre_process(image);

        // inference run
        backend->inference();

        // decode
        decode(src, face_infos);

        return face_infos;
    }

    void FaceDet::pre_process(const cv::Mat &src) const {
        cv::Mat dst;
        cv::resize(src, dst, {backend->input_shape0.width, backend->input_shape0.height});

        for (int c = 0; c < backend->input_shape0.channel; c++) {
            for (int i = 0; i < backend->input_shape0.height; i++) {
                for (int j = 0; j < backend->input_shape0.width; j++) {
                    float pix = dst.ptr<uchar>(i)[j * backend->input_shape0.channel + c];
                    backend->host_input_vec0[c * backend->input_shape0.height * backend->input_shape0.width +
                                             i * backend->input_shape0.width + j] =
                            static_cast<float>(pix / 1.0) - static_cast<float>(mean.at(c));
                }
            }
        }
    }

    void FaceDet::decode(cv::Mat &src, std::vector<DetFaceInfo> &face_infos) {
        // 按分数排序，并降序返回
        std::vector<float> scores(conf_shape->height);
        int count = 0;

        float max_score = -10000.0f;
        for (int i = 0; i < conf_shape->height; ++i) {
            int e_idx = i * conf_shape->width + 1;
            auto score = conf->at(e_idx);
            scores.at(i) = score;
            ++count;
        }

        // 阈值判断
        int conf_end_idx = 0;
        auto score_sort_idxs = sort_indexes(scores);
        for (int i = 0; i < score_sort_idxs.size(); ++i) {
            auto score = scores.at(score_sort_idxs.at(i));
            if (score < confidence_threshold) {
                conf_end_idx = i;
                break;
            }
        }

#ifdef _WIN32
        score_sort_idxs = std::vector<size_t>(score_sort_idxs.begin(), score_sort_idxs.begin() + conf_end_idx);
#elif __linux__
        score_sort_idxs = std::vector<size_t>(score_sort_idxs.begin(), score_sort_idxs.begin() + conf_end_idx);
#endif

        // 按 score_sort_idxs 取 boxes 和 landmarks
        std::vector<std::vector<float>> boxes;
        std::vector<std::vector<float>> lanmarks;

        for (size_t real_idx : score_sort_idxs) {
            std::vector<float> _tmp_box;
            for (int j = 0; j < loc_shape->width; ++j) {
                _tmp_box.emplace_back(loc->at(real_idx * loc_shape->width + j));
            }

            boxes.emplace_back(_tmp_box);

            std::vector<float> _tmp_landms;
            for (int k = 0; k < landms_shape->width; ++k) {
                _tmp_landms.emplace_back(landms->at(real_idx * landms_shape->width + k));
            }
            lanmarks.emplace_back(_tmp_landms);
        }

        // decode boxes
        for (int i = 0; i < score_sort_idxs.size(); ++i) {
            auto sort_idx = score_sort_idxs.at(i);
            auto &box = boxes.at(i);

            box.at(0) = prior_data[sort_idx][0] + box.at(0) * variance[0] * prior_data[sort_idx][2];
            box.at(1) = prior_data[sort_idx][1] + box.at(1) * variance[0] * prior_data[sort_idx][3];
            box.at(2) = prior_data[sort_idx][2] * std::exp(box.at(2) * variance[1]);
            box.at(3) = prior_data[sort_idx][3] * std::exp(box.at(3) * variance[1]);

            box.at(0) -= static_cast<float>(box.at(2) / 2.0);
            box.at(1) -= static_cast<float>(box.at(3) / 2.0);
            box.at(2) += box.at(0);
            box.at(3) += box.at(1);

            box.at(0) *= static_cast<float>(src.cols) / resize_ratio;
            box.at(1) *= static_cast<float>(src.rows) / resize_ratio;
            box.at(2) *= static_cast<float>(src.cols) / resize_ratio;
            box.at(3) *= static_cast<float>(src.rows) / resize_ratio;
        }

        // decode landmarks
        for (int i = 0; i < score_sort_idxs.size(); ++i) {
            auto sort_idx = score_sort_idxs.at(i);
            auto &land = lanmarks.at(i);

            for (int j = 0; j < land.size(); ++j) {
                auto p_id = j % 2;
                land.at(j) = prior_data[sort_idx][p_id] + land.at(j) * variance[0] * prior_data[sort_idx][p_id+2];
                if (p_id == 0) land.at(j) *= static_cast<float>(src.cols) / resize_ratio;
                else land.at(j) *= static_cast<float>(src.rows) / resize_ratio;
            }
        }

        // nms && confidence_threshold
        std::vector<int> final_keep_idxs;
        std::set<int> nms_ids_set;

        int alive_id = 0;
        while (alive_id < boxes.size()) {

            if (nms_ids_set.count(alive_id)) {
                ++alive_id;
                continue;
            }

            final_keep_idxs.emplace_back(alive_id);
            nms_ids_set.insert(alive_id);

            auto &box0 = boxes.at(alive_id);

            for (int i = alive_id+1; i < boxes.size(); ++i) {
                if (nms_ids_set.count(i)) continue;

                cv::Mat tmp0 = src.clone();

                auto &box1 = boxes.at(i);

                int box0_w = static_cast<int>(std::abs(box0.at(2) - box0.at(0)));
                int box0_h = static_cast<int>(std::abs(box0.at(3) - box0.at(1)));
                int box1_w = static_cast<int>(std::abs(box1.at(2) - box1.at(0)));
                int box1_h = static_cast<int>(std::abs(box1.at(3) - box1.at(1)));

                int x0 = static_cast<int>(std::max(box0.at(0), box1.at(0)));
                int y0 = static_cast<int>(std::max(box0.at(1), box1.at(1)));
                int x1 = static_cast<int>(std::min(box0.at(2), box1.at(2)));
                int y1 = static_cast<int>(std::min(box0.at(3), box1.at(3)));

                if (x0 > x1 || y0 > y1) {
                    continue;
                }

                int _w = std::max(0, std::abs(x1 - x0) + 1);
                int _h = std::max(0, std::abs(y1 - y0) + 1);

                auto over_area =static_cast<float>(_w * _h);
                float union_area = static_cast<float>(box0_w) * static_cast<float>(box0_h) + static_cast<float>(box1_w) * static_cast<float>(box1_h);
                auto iou_value = over_area / std::abs(union_area - over_area + 1);
                if (iou_value >= nms_threshold) {
                    nms_ids_set.insert(i);
                }
            }
            ++alive_id;
        }

        // check boxes
        check_boxes(src, boxes);

        for (int final_keep_idx : final_keep_idxs) {
            auto &real_box = boxes.at(final_keep_idx);
            auto &_real_landmk = lanmarks.at(final_keep_idx);

            float pts[10];
            for (int i = 0; i < 5; ++i) {
                pts[2 * i] = _real_landmk[2 * i];
                pts[2 * i + 1] = _real_landmk[2 * i + 1];
            }

            cv::Mat mat_arcface_dst(5, 2, CV_32FC1, pts);

            // ref: https://github.com/deepinsight/insightface/issues/481
            auto M = similarTransform(mat_arcface_dst, mat_arcface_src);

            int x0 = static_cast<int>(real_box.at(0));
            int y0 = static_cast<int>(real_box.at(1));
            int w0 = static_cast<int>(real_box.at(2) - real_box.at(0));
            int h0 = static_cast<int>(real_box.at(3) - real_box.at(1));

            cv::Rect2i rect;
            rect.x = x0;
            rect.y = y0;
            rect.width = w0;
            rect.height = h0;

            // todo  更详细的 rect 坐标检查
            // if (rect.x < 0) rect.x = 1;
            // if (rect.y < 0) rect.x = 1;

            cv::Mat MM(2, 3, CV_32FC1);
            memcpy(MM.data, M.data, 2 * 3 * sizeof(float));

            cv::Mat box_face = src(rect);
            cv::Mat align_face;

            cv::warpAffine(src, align_face, MM, {align_dim, align_dim});

            DetFaceInfo now_info;

            now_info.rect = rect;
            now_info.ori_face = box_face.clone();
            now_info.align_face = align_face.clone();
            face_infos.emplace_back(now_info);
        }
    }


}
