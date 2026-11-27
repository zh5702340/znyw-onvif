package org.example;

import com.sun.jna.Library;
import com.sun.jna.Native;
import com.sun.jna.Platform;
import com.sun.jna.Pointer;

import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.MalformedURLException;
import java.net.URL;

import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.Arrays;
import static java.lang.Math.abs;

import java.util.Base64;

public class Main {

    // 定义 c abi 接口
    public interface CLibraryOnvif extends Library {
        static CLibraryOnvif load_lib() {
            String lib_name;
            if (Platform.isWindows()) {
                lib_name = "/libs/donvif.dll";
            } else if (Platform.isLinux()) {
                lib_name = "/libs/libonvif.so";
            } else {
                throw new UnsupportedOperationException("Unsupported platform: " + System.getProperty("os.name"));
            }
            return Native.load(lib_name, CLibraryOnvif.class);
        }

        CLibraryOnvif INSTANCE = load_lib();
        Pointer onvif_create(String ip, String uname, String passwd);
        void onvif_destroy(Pointer onvif_handle);
        int onvif_get_info(Pointer onvif_handle, byte[] out_buf, int buf_size);     // 返回 json 字符串
        int onvif_get_state(Pointer onvif_handle, byte[] out_buf, int buf_size);    // 返回 json 字符串
        int onvif_get_last_error(Pointer onvif_handle, byte[] out_buf, int buf_size);  // 返回字符串
        int onvif_get_snapshot_uri(Pointer onvif_handle, byte[] out_buf, int buf_size);   // 返回字符串
        boolean onvif_controller(Pointer onvif_handle, int act_id, float p, float t, float z, float f);
    }

    // 抓图并转 base64
    public static String download_img2base64(String uri) throws IOException {
        URL url = new URL(uri);
        // 生成请求
        HttpURLConnection connection = (HttpURLConnection) url.openConnection();

        int responseCode = connection.getResponseCode();
        if (responseCode == HttpURLConnection.HTTP_OK) {
            InputStream inputStream = connection.getInputStream();
            byte[] imageBytes = inputStream.readAllBytes();
            return Base64.getEncoder().encodeToString(imageBytes);
        }
        return "";
    }

    // 简易判断 - 球机是否已经停止
    public static boolean ptz_state_is_idle(Pointer onvif_handle) throws InterruptedException {
        int buf_size = 1024;
        byte[] out_buf = new byte[buf_size];
        int out_size = CLibraryOnvif.INSTANCE.onvif_get_state(onvif_handle, out_buf, buf_size);
        String stateString = new String(out_buf, 0, out_size);
        // 可以用 json 来解析，这里只简单判断字符串
        return stateString.contains("\"is_idle\":true");
    }

    static void main() throws InterruptedException, IOException {
        IO.println("onvif 控制测试");
        // 初始化
        Pointer onvif_handle = CLibraryOnvif.INSTANCE.onvif_create("192.168.0.108", "admin", "test@123456");

        // 获取 info
        int buf_size = 1024;
        byte[] out_buf = new byte[buf_size];
        int out_size = CLibraryOnvif.INSTANCE.onvif_get_info(onvif_handle, out_buf, buf_size);
        if (out_size < 0) {
            // 如果小于 0 ，比如 out_size = -2048,说明 buf 长度不够，真实的长度为 2048
            buf_size = abs(out_size);
            out_buf = new byte[buf_size];
            out_size = CLibraryOnvif.INSTANCE.onvif_get_info(onvif_handle, out_buf, buf_size);
        }

        String infoString = new String(out_buf, 0, out_size);

        System.out.println("系统信息（json字符串）： ");
        System.out.println(infoString);
        Arrays.fill(out_buf, (byte) 0);
        Thread.sleep(2000);

        // 获取抓图地址并且转为base64字符串
        out_size = CLibraryOnvif.INSTANCE.onvif_get_snapshot_uri(onvif_handle, out_buf, buf_size);
        String snapshotString = new String(out_buf, 0, out_size);
        System.out.println("抓图地址（字符串）： ");
        System.out.println(snapshotString);
        Arrays.fill(out_buf, (byte) 0);
        Thread.sleep(2000);
        // 下载并转为 base64字符串
        // 如果后续接的是请求推理后端，需要先把图片 resize 到推理规定的 1920x1080 后，再转成base64
        String imgBase64Str = download_img2base64(snapshotString);
        Files.write(Paths.get("imgbase64.txt"), imgBase64Str.getBytes());


        // 获取状态
        out_size = CLibraryOnvif.INSTANCE.onvif_get_state(onvif_handle, out_buf, buf_size);
        String stateString = new String(out_buf, 0, out_size);
        System.out.println("PTZ状态（json 字符串）： ");
        System.out.println(stateString);
        Arrays.fill(out_buf, (byte) 0);
        Thread.sleep(2000);

        // 获取最后一个 err
        out_size = CLibraryOnvif.INSTANCE.onvif_get_last_error(onvif_handle, out_buf, buf_size);
        String errString = new String(out_buf, 0, out_size);
        System.out.println("最后一个错误（字符串）： ");
        if (errString.isEmpty())
            System.out.println("字符串为空");
        else
            System.out.println(errString);
        Arrays.fill(out_buf, (byte) 0);
        Thread.sleep(2000);

        // PTZ 移动
        // act id 0 ~ 8 属于 “继续动作”，指令分为 2 个，第一个是开始运动，第二个是停止运动
        // 0: zoom 缩小；  1: 上；       2: zoom 放大；
        // 3: 左          4:原点        5: 右
        // 6: 聚焦-        7: 下        8: 聚焦+
        // goto 动作只有一个，会持续一段时间，需要每隔一段时间获取PTZ状态是否为 idle 来判断动作是否完成
        // 9: goto anywhere ptz    10: goto anywhere ptzf
        // 11: 聚焦动作（直接调整到指定 F 值）
        // 停止动作，主要针对 0 ~ 8的行为
        // 12: 停止 ptz 动作，包括 zoom，上下左右
        // 13: 停止 聚焦动作

        // PTZ 动作 0、1、2、3、5、7
        System.out.println("zoom +");
        boolean ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 2, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 12, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);


        System.out.println("up");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 1, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 12, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);

        System.out.println("zoom -");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 0, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 12, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);

        System.out.println("left");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 3, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 12, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);

        System.out.println("right");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 5, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 12, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);

        System.out.println("down");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 7, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 12, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);

        // 聚焦动作 6、8
        System.out.println("focus +");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 8, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 13, 0.0F, 0.0F, 0.0F, 0.0F);
        Thread.sleep(2000);

        // 9  goto anywhere ptz
        System.out.println("goto anywhere ptz");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 9, -0.785778F, 0.601091F, 0.031250F, 0.0F);
        while (true) {
            // 通过不间断地查询状态，当为闲时则进行下一步
            boolean is_idle = ptz_state_is_idle(onvif_handle);
            if (is_idle) {
                Thread.sleep(1000);
                break;
            }
            Thread.sleep(1000);
        }

        // 10  goto anywhere ptzf
        System.out.println("goto anywhere ptzf");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 10, -0.619667F, 0.601091F, 0.031250F, 1.0F);
        while (true) {
            boolean is_idle = ptz_state_is_idle(onvif_handle);
            if (is_idle) {
                Thread.sleep(1000);
                break;
            }
            Thread.sleep(1000);
        }

        // 11 聚焦动作（直接调整到 F 值）
        System.out.println("focus absolute");
        ret = CLibraryOnvif.INSTANCE.onvif_controller(onvif_handle, 11, 0.0F, 0.0F, 0.0F, 0.5F);
        Thread.sleep(5000);     // 可以不断获取状态判断是否走到指定位置

        // 清理
        CLibraryOnvif.INSTANCE.onvif_destroy(onvif_handle);

    }
}
