//
// Created by qxx on 2026/1/9.
//

#include <face_utils.h>
#include <vector>
#include <cmath>
#include <stdexcept>

namespace FaceDet {
    cv::Mat meanAxis0(const cv::Mat &src)
    {
        const int num = src.rows;
        const int dim = src.cols;

        // x1 y1
        // x2 y2

        cv::Mat output(1,dim,CV_32F);
        for(int i = 0 ; i <  dim; i ++)
        {
            float sum = 0 ;
            for(int j = 0 ; j < num ; j++)
            {
                sum+=src.at<float>(j,i);
            }
            output.at<float>(0,i) = sum/ static_cast<float>(num);
        }

        return output;
    }

    cv::Mat elementwiseMinus(const cv::Mat &A,const cv::Mat &B)
    {
        cv::Mat output(A.rows,A.cols,A.type());

        assert(B.cols == A.cols);
        if(B.cols == A.cols)
        {
            for(int i = 0 ; i <  A.rows; i ++)
            {
                for(int j = 0 ; j < B.cols; j++)
                {
                    output.at<float>(i,j) = A.at<float>(i,j) - B.at<float>(0,j);
                }
            }
        }
        return output;
    }

    cv::Mat varAxis0(const cv::Mat &src)
    {
        cv::Mat temp_ = elementwiseMinus(src,meanAxis0(src));
        cv::multiply(temp_ ,temp_ ,temp_ );
        return meanAxis0(temp_);

    }

    int MatrixRank(const cv::Mat& M)
    {
        cv::Mat w, u, vt;
        cv::SVD::compute(M, w, u, vt);
        cv::Mat1b nonZeroSingularValues = w > 0.0001;
        int rank = countNonZero(nonZeroSingularValues);
        return rank;

    }

    //    References
    //    ----------
    //    .. [1] "Least-squares estimation of transformation parameters between two
    //    point patterns", Shinji Umeyama, PAMI 1991, DOI: 10.1109/34.88573
    //
    //    """
    //
    //    Anthor:Jack Yu
    cv::Mat similarTransform(const cv::Mat& src,const cv::Mat& dst) {
        int num = src.rows;
        int dim = src.cols;
        cv::Mat src_mean = meanAxis0(src);
        cv::Mat dst_mean = meanAxis0(dst);
        cv::Mat src_demean = elementwiseMinus(src, src_mean);
        cv::Mat dst_demean = elementwiseMinus(dst, dst_mean);
        cv::Mat A = (dst_demean.t() * src_demean) / static_cast<float>(num);
        cv::Mat d(dim, 1, CV_32F);
        d.setTo(1.0f);
        if (cv::determinant(A) < 0) {
            d.at<float>(dim - 1, 0) = -1;

        }
        cv::Mat T = cv::Mat::eye(dim + 1, dim + 1, CV_32F);
        cv::Mat U, S, V;
        cv::SVD::compute(A, S,U, V);

        // the SVD function in opencv differ from scipy .


        int rank = MatrixRank(A);
        if (rank == 0) {
            assert(rank == 0);

        } else if (rank == dim - 1) {
            if (cv::determinant(U) * cv::determinant(V) > 0) {
                T.rowRange(0, dim).colRange(0, dim) = U * V;
            } else {
                auto s = d.at<float>(dim - 1, 0) = -1;
                d.at<float>(dim - 1, 0) = -1;

                T.rowRange(0, dim).colRange(0, dim) = U * V;
                cv::Mat diag_ = cv::Mat::diag(d);
                cv::Mat twp = diag_*V; //np.dot(np.diag(d), V.T)
                cv::Mat B = cv::Mat::zeros(3, 3, CV_8UC1);
                cv::Mat C = B.diag(0);
                T.rowRange(0, dim).colRange(0, dim) = U* twp;
                d.at<float>(dim - 1, 0) = static_cast<float>(s);
            }
        }
        else{
            cv::Mat diag_ = cv::Mat::diag(d);
            cv::Mat twp = diag_*V.t(); //np.dot(np.diag(d), V.T)
            cv::Mat res = U* twp; // U
            T.rowRange(0, dim).colRange(0, dim) = U *  diag_ * V;
        }
        cv::Mat var_ = varAxis0(src_demean);
        float val = static_cast<float>(cv::sum(var_).val[0]);
        cv::Mat res;
        cv::multiply(d,S,res);
        float scale =  static_cast<float>(1.0/val*cv::sum(res).val[0]);
        cv::Mat  temp1 = T.rowRange(0, dim).colRange(0, dim) * src_mean.t();
        cv::Mat  temp2 = scale * temp1;
        cv::Mat  temp3 = dst_mean - temp2.t();
        T.at<float>(0,2) = temp3.at<float>(0);
        T.at<float>(1,2) = temp3.at<float>(1);
        T.rowRange(0, dim).colRange(0, dim) *= scale; // T[:dim, :dim] *= scale

        return T;
    }




    float cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b) {
        if (a.size() != b.size()) {
            throw std::invalid_argument("Vectors must have the same length.");
        }

        float dotProduct = 0.0;
        float normA = 0.0, normB = 0.0;

        for (size_t i = 0; i < a.size(); ++i) {
            dotProduct += a[i] * b[i];
            normA += a[i] * a[i];
            normB += b[i] * b[i];
        }

        if (normA == 0 || normB == 0) {
            return 0.0;
        }

        return dotProduct / (std::sqrt(normA) * std::sqrt(normB));
    }

    float cosineSimilarity(const float * a, const float * b, int arr_size) {
        float dotProduct = 0.0;
        float normA = 0.0, normB = 0.0;

        for (size_t i = 0; i < arr_size; ++i) {
            dotProduct += a[i] * b[i];
            normA += a[i] * a[i];
            normB += b[i] * b[i];
        }

        if (normA == 0 || normB == 0) {
            return 0.0;
        }

        return dotProduct / (std::sqrt(normA) * std::sqrt(normB));
    }

    void base64Str2cvMat(cv::Mat &img, const std::string &base64str) {
        std::string decode_base64_img = base64_decode(base64str);
        std::vector<char> contents(decode_base64_img.begin(), decode_base64_img.end());
        img = cv::imdecode(contents, cv::IMREAD_COLOR);
    }

    // 计算 L2 范数 (模长)
    float l2_norm(const std::vector<float> &v) {
        float sum_sq = std::inner_product(v.begin(), v.end(), v.begin(), 0.0f);
        return std::sqrt(sum_sq);
    }

    // 计算余弦相似度
    float cosine_similarity(const std::vector<float> &v1, const std::vector<float> &v2) {
        if (v1.size() != v2.size()) {
            throw std::invalid_argument("Vectors must have the same size.");
        }

        float dot_product = std::inner_product(v1.begin(), v1.end(), v2.begin(), 0.0f);
        float norm_v1 = l2_norm(v1);
        float norm_v2 = l2_norm(v2);
        if (norm_v1 == 0 || norm_v2 == 0) {
            return 0.0f; // Handle zero vectors
        }
        return dot_product / (norm_v1 * norm_v2);
    }
}