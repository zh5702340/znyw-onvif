#include <thread>
#include <csignal> // 包含信号处理所需头文件
#include <atomic>   // 使用 atomic<bool> 更安全地在线程间共享标志

#include "../src/onvif_controller.h"
#include "opencv2/core.hpp"
#include "opencv2/freetype.hpp"
#include "opencv2/highgui.hpp"
#include "opencv2/videoio.hpp"
#include "opencv2/imgproc.hpp"

#ifdef __linux__
std::atomic<bool> signal_flag(false);
// 信号处理函数
// 注意：此函数内部只能调用异步信号安全的函数！
void signal_handler(int signal) {
    std::cout << "\n收到信号 " << signal << " (通常是 SIGINT, Ctrl+C)" << std::endl; // cout 通常被认为是安全的，但严格来说不是100% async-signal-safe
    // 最安全的做法是只设置标志
    signal_flag.store(true); // 原子地设置标志
    // 不要在信号处理函数中做复杂的清理工作！！！
}
#endif

cv::Scalar color_panel_bg = CV_RGB(54, 54, 54);
cv::Scalar color_panel_botton = CV_RGB(130, 130, 130);
cv::Scalar color_panel_botton_txt = CV_RGB(189, 183, 107);
cv::Scalar color_firebrick = CV_RGB(255, 48, 48);

struct onvifState {
    float P{};
    float T{};
    float Z{};
    float F{};
    bool is_idle = false; // -1: 未知； 0: 闲； 1: 忙
};

long _get_unix_seconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

class TestOnvif {
public:
    TestOnvif(std::string &_ip, std::string &_uname, std::string &_passwd, int _channel_no) :
    ip(_ip), uname(_uname), passwd(_passwd), channel_no(_channel_no),
    onvif_controller(ip, uname, passwd, channel_no) {

    }

    ~TestOnvif() = default;

    void init() {
#ifdef __linux__
        struct sigaction sa{};
        // 清零结构体
        // memset(&sa, 0, sizeof(sa)); // 也可以用这个，但 sigemptyset 更规范
        sa.sa_handler = signal_handler; // 设置信号处理函数
        sigemptyset(&sa.sa_mask);       // 初始化信号掩码，不阻塞任何额外信号
        sa.sa_flags = 0;                // 没有特殊标志

        // 注册 SIGINT (Ctrl+C) 信号的处理函数
        if (sigaction(SIGINT, &sa, nullptr) == -1) {
            perror("sigaction SIGINT"); // perror 用于打印系统调用错误
            set_quit();
            return;
        }
        // 注册 SIGTERM (kill 默认发送的信号) 信号的处理函数
        if (sigaction(SIGTERM, &sa, nullptr) == -1) {
            perror("sigaction SIGTERM");
            set_quit();
            return;
        }
#endif
        // onvif_controller.init();
        ft2 = cv::freetype::createFreeType2();
        ft2->loadFontData("../data/fonts/LXGWWenKaiGBScreen.ttf", 0);
        bg = cv::Mat(height, width + side_w,CV_8UC3, cv::Scalar(0, 0, 0));
        side_btn = cv::Mat(height - side_ptz_h, side_w,CV_8UC3, color_panel_bg);
        side_status = cv::Mat(side_ptz_h, side_w, CV_8UC3, color_panel_bg);
        rect_frame = cv::Rect(0, 0, width, height);
        rect_side_btn = cv::Rect(width, side_ptz_h, side_w, height - side_ptz_h);
        rect_side_status = cv::Rect(width, 0, side_w, side_ptz_h);
    };

    void set_quit() {
        is_quit = true;
    }

    void run() {
        // 初始化流
        cv::namedWindow(window_name, cv::WINDOW_NORMAL);
        cv::VideoCapture stream = cv::VideoCapture(onvif_controller.onvif_info.stream_info.rtsp_uri, cv::CAP_FFMPEG);
        cv::setMouseCallback(window_name, static_on_mouse, this);

        width = static_cast<int>(stream.get(cv::CAP_PROP_FRAME_WIDTH));
        height = static_cast<int>(stream.get(cv::CAP_PROP_FRAME_HEIGHT));

        init();

        // 启动 onvif 后端
        std::thread t_onvif([=]() {
            get_status();
        });
        t_onvif.detach();

        // 画 btn 区域
        draw_side_btn();

        while (true) {
            if (!stream.read(frame)) {
                printf("stream over!!\n");
                is_quit = true;
                break;
            }
#ifdef __linux__
            if (signal_flag.load() || is_quit) break;
#endif

            draw_status();

            cv::imshow(window_name, bg);
            int key = cv::waitKey(30);
            if (key == 'q' || key == 'Q' || key == 27) {
                is_quit = true;

                break;
            }
        }
        is_quit = true;
        std::this_thread::sleep_for(std::chrono::seconds(2));
        printf("main quit!!\n");
    }

public:
    static void static_on_mouse(int event, int x, int y, int flags, void* param) {
        auto * app = static_cast<TestOnvif *>(param);
        if (app) {
            app->on_mouse(event, x, y, flags, param);
        }
    }

    void on_mouse(int event, int x, int y, int flags, void* param) {
        int act_id = -1;

        cv::Point pt = {x, y};
        for (int i = 0; i < btn_rect_vec.size(); i++) {
            auto &rect = btn_rect_vec.at(i);
            if (rect.contains(pt)) {
                act_id = i;
                break;
            }
        }

        // set zero 的序号为 9
        if (act_id == 9) act_id = 14;

        if (act_id != -1) {
            if (event == cv::EVENT_LBUTTONDOWN) {
                onvif_controller.cam_action_controller(act_id);
            }
            if (event == cv::EVENT_LBUTTONUP) {
                if (act_id == 6 || act_id == 8)
                    onvif_controller.cam_action_controller(13);
                else if (act_id == 4)
                    onvif_controller.cam_action_controller(4);
                else if (act_id == 14) {}
                else
                    onvif_controller.cam_action_controller(12);
            }
        }
    }

protected:
    void get_status() {
        while (!is_quit) {
            std::this_thread::sleep_for((std::chrono::milliseconds(800)));
            onvif_controller.runtime_status();

            onvif_ptz_state.P = onvif_controller.runtime_ptz_state.P;
            onvif_ptz_state.T = onvif_controller.runtime_ptz_state.T;
            onvif_ptz_state.Z = onvif_controller.runtime_ptz_state.Z;
            onvif_ptz_state.F = onvif_controller.runtime_ptz_state.F;
            onvif_ptz_state.is_idle = onvif_controller.runtime_ptz_state.is_idle;
        }
        printf("get_status quit!!\n");
    }

    void draw_side_btn() {
        int ptz_start_w = 20;
        int ptz_start_h = 100;
        int ptz_botton_w = 80;
        int ptz_botton_h = 40;
        int padding = 20;

        std::vector<std::string> btns = {
            "Z-", "上", "Z+",
            "左", "原点", "右",
            "F-", "下", "F+"
        };

        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                int bx0 = ptz_start_w + j * (padding + ptz_botton_w);
                int by0 = ptz_start_h + i * padding + i * ptz_botton_h;
                int bx2 = bx0 + ptz_botton_w;
                int by2 = by0 + ptz_botton_h;

                cv::Point btn_pt0 = {bx0, by0};
                cv::Point btn_pt1 = {bx2, by0};
                cv::Point btn_pt2 = {bx2, by2};
                cv::Point btn_pt3 = {bx0, by2};
                cv::Point txt_pt;

                int _h = by2 - by0;
                int _w = bx2 - bx0;

                auto rect = cv::Rect(width + bx0, side_ptz_h+by0, _w, _h);
                btn_rect_vec.emplace_back(rect);

                int index = i * 3 + j;

                if (index == 4) {
                    txt_pt = cv::Point(static_cast<int>(bx0 + ptz_botton_w * .1),
                                       static_cast<int>(by0 + ptz_botton_h * .8));
                } else {
                    txt_pt = cv::Point(static_cast<int>(bx0 + ptz_botton_w * .3),
                                       static_cast<int>(by0 + ptz_botton_h * .8));
                }

                cv::rectangle(side_btn, btn_pt0, btn_pt2, color_panel_botton, -1);
                ft2->putText(side_btn, btns.at(index), txt_pt,
                             36, color_panel_botton_txt, cv::FILLED, cv::LINE_AA, true);
            }
        }

        int bx0 = ptz_start_w ;
        int by0 = ptz_start_h + 6 * padding + 6 * ptz_botton_h;
        int bx2 = bx0 + + 2 * ptz_botton_w;
        int by2 = by0 + ptz_botton_h;

        auto rect = cv::Rect(width + bx0, side_ptz_h+by0, bx2 - bx0, by2- by0);
        btn_rect_vec.emplace_back(rect);

        cv::Point btn_pt0 = {bx0, by0};
        cv::Point btn_pt1 = {bx2, by0};
        cv::Point btn_pt2 = {bx2, by2};
        cv::Point btn_pt3 = {bx0, by2};
        cv::Point txt_pt = cv::Point(static_cast<int>(bx0 + ptz_botton_w * .1),
                                       static_cast<int>(by0 + ptz_botton_h * .8));

        cv::rectangle(side_btn, btn_pt0, btn_pt2, color_panel_botton, -1);
        ft2->putText(side_btn, "设置原点", txt_pt,
                     36, color_panel_botton_txt, cv::FILLED, cv::LINE_AA, true);
    }

    void draw_status() {
        side_status.setTo(color_panel_bg);

        int p_x = 20;
        int p_y = 30;
        int fontsize = 28;
        int padding = 80;

        char txt[100];
        for (int i = 0; i < 5; i++) {
            switch (i) {
                case 0:
                    sprintf(txt, "P:    %f", onvif_ptz_state.P);
                    break;
                case 1:
                    sprintf(txt, "T:    %f", onvif_ptz_state.T);
                    break;
                case 2:
                    sprintf(txt, "Z:    %f", onvif_ptz_state.Z);
                    break;
                case 3:
                    sprintf(txt, "F:    %f", onvif_ptz_state.F);
                    break;
                case 4:
                    sprintf(txt, "state:    %s", onvif_ptz_state.is_idle ? "闲" : "忙");
                    break;
                default:
                    break;
            }
            int pt_y = padding + i * padding;
            ft2->putText(side_status, txt, {p_x, pt_y},
                     fontsize, color_panel_botton_txt, cv::FILLED, cv::LINE_AA, true);
        }

        frame.copyTo(bg(rect_frame));
        side_btn.copyTo(bg(rect_side_btn));
        side_status.copyTo(bg(rect_side_status));
    }

protected:
    onvifState onvif_ptz_state;
    bool is_quit = false;

    std::string window_name = "bg";
    cv::Mat frame, bg, side_btn, side_status;
    cv::Rect rect_frame, rect_side_btn, rect_side_status;
    int width{}, height{};
    int side_w = 320;
    int side_ptz_h = 500;
    cv::Ptr<cv::freetype::FreeType2> ft2;

    std::string ip = "192.168.1.108";
    std::string uname = "admin";
    std::string passwd = "test@123456";
    int channel_no = 1;

    OnViF::OnvifController onvif_controller;
    std::vector<cv::Rect> btn_rect_vec;
};


int main() {
    int channel_no = 1;

    // std::string ip = "192.168.1.120";
    // std::string uname = "admin";
    // std::string passwd = "Zcsd@2025";

    // std::string ip = "192.168.1.112";
    // std::string uname = "admin";
    // std::string passwd = "test@123456";

    std::string ip = "192.168.1.108";
    std::string uname = "admin";
    std::string passwd = "test@123456";

    // std::string ip = "192.168.1.110";
    // std::string uname = "admin";
    // std::string passwd = "admin123456";

    // std::string ip = "192.168.1.113";
    // std::string uname = "admin";
    // std::string passwd = "Zcsd@2025";

    TestOnvif test_onvif = TestOnvif(ip, uname, passwd, channel_no);
    // printf("初始化完成。准备run\n");
    test_onvif.run();
}