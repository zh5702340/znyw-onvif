//
// Created by qxx on 2026/1/9.
//

#ifndef CPP_IPI_FOLLOW_FACE_UTILS_H
#define CPP_IPI_FOLLOW_FACE_UTILS_H

#pragma once

#include <iostream>
#include <fstream>
#include <cmath>
#include <codecvt>
#include <regex>
#include "set"
#include <numeric>
#include "base64.h"
#include<opencv2/opencv.hpp>


namespace FaceDet {
    // 降序返回排序
    template<typename T>
    std::vector<size_t> sort_indexes(const std::vector<T> &v) {
        // 初始化索引向量
        std::vector<size_t> idx(v.size());
        //使用iota对向量赋0~？的连续值
        std::iota(idx.begin(), idx.end(), 0);
        // 通过比较v的值对索引idx进行排序
        std::sort(idx.begin(), idx.end(), [&v](size_t i1, size_t i2) { return v[i1] > v[i2]; });
        return idx;
    }

    cv::Mat meanAxis0(const cv::Mat &src);

    cv::Mat elementwiseMinus(const cv::Mat &A, const cv::Mat &B);

    cv::Mat varAxis0(const cv::Mat &src);

    int MatrixRank(const cv::Mat &M);

    cv::Mat similarTransform(const cv::Mat &src, const cv::Mat &dst);

    float cosineSimilarity(const std::vector<float> &a, const std::vector<float> &b);

    float cosineSimilarity(const float *a, const float *b, int arr_size);

    void base64Str2cvMat(cv::Mat &img, const std::string &base64str);

    float l2_norm(const std::vector<float> &v);

    float cosine_similarity(const std::vector<float> &v1, const std::vector<float> &v2);
}

#endif //CPP_IPI_FOLLOW_FACE_UTILS_H
