//
// Created by qxx on 2026/1/9.
//

#include "human_det.h"

namespace Human {
    void HumanDet::init(const char *buf, const size_t buf_size) {
        human_det.init(buf, buf_size, 1, human_conf_thresh, .5);
    }

    void HumanDet::init(const std::string &bin_file) {
        human_det.init(bin_file, 1, human_conf_thresh, .5);
    }

    std::vector<DetHumanInfo> HumanDet::process(cv::Mat &src) {
        std::vector<DetHumanInfo> human_infos;

        // 预处理
        det_outs.clear();
        human_det.process(src, det_outs);

        for (auto & det_out : det_outs) {
            DetHumanInfo det_human_info;

            cv::Rect2i rect = {
                det_out.box.point0.x, det_out.box.point0.y, det_out.box.w, det_out.box.h
            };

            det_human_info.rect = rect;
            cv::Mat human = src(rect).clone();
            det_human_info.human = human;
            human_infos.emplace_back(det_human_info);
        }

        return human_infos;
    }

}
