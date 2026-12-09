#include <iostream>
#include <opencv2/core/mat.hpp>
#include <vector>
#include <opencv2/opencv.hpp>


int main (){
    cv::Mat imgG;
    std::string path_coin = "input/coins.png";
    cv::Mat img_coin = cv::imread(path_coin);
    
    if (img_coin.empty()) {
        std::cout << "无法读取图像" << std::endl;
        return -1;
    }

    cv::cvtColor(img_coin, imgG, cv::COLOR_BGR2GRAY);
    cv::Mat blur_img;
    cv::GaussianBlur(imgG, blur_img, cv::Size(5, 5), 1.5);
    std::vector<cv::Vec3f> circles;
    cv::HoughCircles(blur_img, circles, cv::HOUGH_GRADIENT,
                1, 45, 200, 20, 18, 50);
    //开始裁剪和计数
    cv::Mat result = img_coin.clone();
    int count = 0;
    for (size_t i = 0; i < circles.size(); i++) {
        int x = cvRound(circles[i][0]);
        int y = cvRound(circles[i][1]);
        int r = cvRound(circles[i][2]);

          count++;
        //感兴趣
        cv::Rect box(x - r, y - r, 2 * r, 2 * r);
        if (box.x < 0) box.x = 0;
        if (box.y < 0) box.y = 0;
        if (box.x + box.width > img_coin.cols) box.width = img_coin.cols - box.x;
        if (box.y + box.height > img_coin.rows) box.height = img_coin.rows - box.y;
        
        std::string name = "output/part1_coin_";
        if (count < 10) name += "0";
        name += std::to_string(count) + ".png";
        cv::imwrite(name, img_coin(box));

        //画图
        cv::circle(result, cv::Point(x, y), r, cv::Scalar(255, 0, 255), 5);
        cv::circle(result, cv::Point(x, y), 3, cv::Scalar(0, 255, 0), -1);
    }
    cv::imwrite("output/part1_coins_result.png", result);
    std::cout << "检测到 " << count << " 个硬币" << std::endl;
    cv::imshow("result", result);
    cv::waitKey(0);
     
    // int thresh = 127;     
    // int maxval = 255;
    //二值化会帮倒忙
    // cv::namedWindow("window", cv::WINDOW_AUTOSIZE);
    // cv::createTrackbar("Thresh", "window", &thresh, 255);
    // cv::imshow("Original", img_coin);
    // while (true) {
    //     cv::threshold(imgG, dst, thresh, 255, cv::THRESH_BINARY);
    //     cv::imshow("dst", dst);
    //     if (cv::waitKey(30) == 'q') break;
    // }
    //cv::imwrite("output/coin_dst.png", dst);
    return 0;
}