#include <iostream>
#include <string>
#include <vector>
#include <opencv2/opencv.hpp>






int main() {
    cv::Mat img = cv::imread("input/shapes.png");
    if (img.empty()) {
        std::cout << "无法读取图像" << std::endl;
        return -1;
    }
   
   
   
   
    cv::Mat gray, binary;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    cv::threshold(gray, binary, 250, 255, cv::THRESH_BINARY_INV);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    
    
    cv::namedWindow("part2", cv::WINDOW_AUTOSIZE);
    cv::createTrackbar("MinArea", "part2", nullptr, 100000);
    cv::createTrackbar("MaxArea", "part2", nullptr, 100000);
    cv::setTrackbarPos("MaxArea", "part2", 100000);

    cv::Mat result;
   
   
   
   
    while (true) {
        int minArea = cv::getTrackbarPos("MinArea", "part2");
        int maxArea = cv::getTrackbarPos("MaxArea", "part2");

        result = img.clone();
        for (size_t i = 0; i < contours.size(); i++) {
            double area = cv::contourArea(contours[i]);
            if (area < minArea || area > maxArea) continue;

            //画轮廓
            cv::drawContours(result, contours, (int)i, cv::Scalar(0, 0, 255), 2);

            //写面积
            cv::Rect box = cv::boundingRect(contours[i]);
            cv::putText(result, std::to_string((int)area),
                        cv::Point(box.x, box.y - 5),
                        cv::FONT_HERSHEY_SIMPLEX, 0.5,
                        cv::Scalar(0, 0, 255), 1);
        }

        cv::imshow("part2", result);
        if (cv::waitKey(30) == 'q') break;
    }

   
   
   
    cv::imwrite("output/part2_contour_area.png", result);
    return 0;
}
