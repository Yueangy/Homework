#include <cstdlib>
#include <opencv2/core.hpp>
#include <opencv2/core/cvdef.h>
#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/opencv.hpp>
#include <vector>
struct lightsv{
    int color;
    cv::Point2f top,bottom,midpoint;
    float width,length,angle;

};
static int distinguishColor(const cv::Mat& bgr,
                       const std::vector<std::vector<cv::Point>>& contours, int i)
  {
      cv::Rect bb = cv::boundingRect(contours[i]);            // 轮廓的外接正框，恒在图内
      cv::Mat mask = cv::Mat::zeros(bb.size(), CV_8U);      // 黑底掩码
      cv::drawContours(mask, contours, i, cv::Scalar(255), 3,   // 用粗线 5 画轮廓
                       cv::LINE_8, cv::noArray(),
                        0, -bb.tl());//或许可以让粗度遂面积变化。。

      cv::Scalar m = cv::mean(bgr(bb), mask);   // 只统计掩码非零的像素
      double ratio = (m[0] - m[2]) / (m[0] + m[2] + 1.0);
      if (ratio >  0.1) return  1;  //蓝
      if (ratio < -0.1) return -1;   //红
      return 0;
  }

  //几何形态判断const cv::RotatedRect& r,
static bool lightGeometry(cv::Point2f p[4],lightsv& lts ) {             
    std::sort(p, p + 4, [](const cv::Point2f& a, const cv::Point2f& b) { return a.y < b.y; });
                                    // 按 y 从小到大排：前两个在上，后两个在下

    lts.top    = (p[0] + p[1]) * 0.5f;  //  上端点 = 上两个角的中点
    lts.bottom = (p[2] + p[3]) * 0.5f;  
    lts.length = cv::norm(lts.top - lts.bottom);   //  长边：上下端点的距离
    lts.width  = cv::norm(p[0] - p[1]);   
    lts.angle   = std::atan2(std::fabs(lts.top.x - lts.bottom.x),
                                    std::fabs(lts.top.y -lts. bottom.y)) * 180.0f / CV_PI;
                                    //  倾角 横向偏移 ÷ 纵向偏移。竖直 = 0°，横躺 = 90°
    return lts.length / lts.width >= 2.5f && lts.angle <= 40.0f;   
}

std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat& src) {
    std::vector<lightsv> ltss;
    std::vector<std::vector<cv::Point2i>> result;
  
    std::vector<std::vector<cv::Point>> counter;
    cv::Mat gray,h,v,mask,a,vis;
    cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
    cv::threshold(gray, mask,190,  255,  cv::THRESH_BINARY);
    //开运算
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN,
                     cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3)));
    cv::findContours(mask,counter,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
   
    for(int i = 0; i < counter.size(); i++)
    {
        cv::RotatedRect rect = cv::minAreaRect(counter[i]);
        if (cv::contourArea(counter[i]) < 20) continue; 
        //几何判断
        cv::Point2f point[4];
        rect.points(point);
        lightsv lts;
        if (!lightGeometry( point,lts)) continue;
        //找颜色
        lts.color = distinguishColor(src, counter, i);
        if (lts.color == 0) continue;
        //记录
        ltss.push_back(lts);
    }
    //找一个灯条的特殊值
    

    //灯条的判断是否为一个装甲板
    for(int j =0;j<ltss.size();j++){

        for(int k =0;k<ltss.size();k++){
            if(j==k)continue;
            if(ltss[j].color!=ltss[k].color)continue;
            if(ltss[j].top.x >ltss[k].top.x)continue;//j一定在k的左边
      
            const float lenMin = std::min(ltss[j].length, ltss[k].length);
            const float lenMax = std::max(ltss[j].length, ltss[k].length);
            const float lenRate = lenMin / lenMax;                    //  长度比

            const cv::Point2f mj = (ltss[j].top + ltss[j].bottom) * 0.5f;   // 灯条中心
            const cv::Point2f mk = (ltss[k].top + ltss[k].bottom) * 0.5f;
            const float distRatio = cv::norm(mj - mk)
                                  / ((ltss[j].length + ltss[k].length) * 0.5f);   // 中心距 ÷ 平均灯长

            const float linkAngle = std::atan2(std::fabs(mj.y - mk.y),
                                               std::fabs(mj.x - mk.x)) * 180.0f / CV_PI;   // 中心连线倾角

         
            if (lenRate < 0.6f) continue;
            if (distRatio < 1.2f || distRatio > 4.5f) continue;
            if (linkAngle > 50.0f) continue;

            if (MAX(ltss[j].angle,ltss[k].angle)-MIN(ltss[j].angle,ltss[k].angle) >=20)
                continue;
           
            std::array<cv::Point2f, 4> kuang  = {ltss[j].top,ltss[j].bottom,ltss[k].bottom,ltss[k].top};
            result.push_back({cv::Point(cvRound(kuang[0].x), cvRound(kuang[0].y)),
                  cv::Point(cvRound(kuang[1].x), cvRound(kuang[1].y)),
                  cv::Point(cvRound(kuang[2].x), cvRound(kuang[2].y)),
                  cv::Point(cvRound(kuang[3].x), cvRound(kuang[3].y))});
        }
    }
    return result;
}