
#include <iostream>
#include <linux/limits.h>
#include <opencv2/core/types.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <string>
#include <vector>
#include <algorithm>
#include <opencv2/opencv.hpp>



void takeSign(const cv::Mat& img, const cv::Mat& mask,cv::Mat& result, const std::string& outPath) {
    //存边缘（这个数据类型我其实没太明白具体是什么）
    std::vector<std::vector<cv::Point>> contours;
    //检测边缘记录拐角
    cv::findContours(mask, contours, cv::RETR_EXTERNAL,
                     cv::CHAIN_APPROX_SIMPLE);

    if (contours.empty()) return;
    //找最大的外轮廓
    int idx = 0;
    double max_area = 0;
    for (int i = 0; i < (int)contours.size(); i++) {
        double area = cv::contourArea(contours[i]);
        if (area > max_area) {
            max_area = area;
            idx = i;
        }
    }
    cv::RotatedRect rect = cv::minAreaRect(contours[idx]);

    cv::Point2f point_s[4];
    //把拐点写进数组
    rect.points(point_s);
    cv::Point2f src[4] = { point_s[1], point_s[2], point_s[3], point_s[0] };
    float w = std::max(cv::norm(src[0] - src[1]), cv::norm(src[2] - src[3]));
    float h = std::max(cv::norm(src[0] - src[3]), cv::norm(src[1] - src[2]));
    cv::Point2f dst[4] = { {0, 0}, {w, 0}, {w, h}, {0, h} };
    cv::Mat matrix = cv::getPerspectiveTransform(src, dst);

    cv::Mat warped_img;
    cv::warpPerspective(img, warped_img, matrix, cv::Size(w, h));
    //转一下
    if (warped_img.rows > warped_img.cols){
         cv::rotate(warped_img, warped_img, cv::ROTATE_90_CLOCKWISE); 
    }

    //画图
    for (int i = 0; i < 4; i++) {
        cv::line(result, point_s[i], point_s[(i + 1) % 4],
                cv::Scalar(0, 0, 255), 3);
    }  
    //存一下  
    cv::imwrite(outPath, warped_img);
}






int main() {
    for (int k = 1; k <= 3; k++) {
        //t通过拼接字符串来遍历三个图像
        std::string path = "images/test" + std::to_string(k) + ".png";
        cv::Mat img = cv::imread(path);
        if (img.empty()) {
            std::cout << "读取失败: " << path << std::endl;
            continue;
        }
        //hsv提取更好
        cv::Mat hsv;
        cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);
        //查好颜色，写掩码
        cv::Mat blueMask, greenMask;
        cv::inRange(hsv, cv::Scalar(100, 100, 50),
                    cv::Scalar(130, 255, 255), blueMask);
        cv::inRange(hsv, cv::Scalar(40, 80, 40),
                    cv::Scalar(90, 255, 255), greenMask);
        //开运算
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
        cv::morphologyEx(blueMask, blueMask, cv::MORPH_OPEN, kernel);
        cv::morphologyEx(greenMask, greenMask, cv::MORPH_OPEN, kernel);
        cv::Mat result = img.clone();
        takeSign(img, blueMask, result,
                      "blue/part1_blue_" + std::to_string(k) + ".png");
        takeSign(img, greenMask, result,
                      "green/part1_green_" + std::to_string(k) + ".png");

        cv::imwrite("part1_result_" + std::to_string(k) + ".png", result);
        cv::imshow("result", result);
        
        cv::waitKey(0);
    }
    return 0;
}

