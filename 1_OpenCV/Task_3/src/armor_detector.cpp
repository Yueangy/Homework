#include <cstdlib>
#include <opencv2/core.hpp>
#include <opencv2/core/cvdef.h>
#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/opencv.hpp>

#include <opencv2/videoio.hpp>
#include<vector>
#include <filesystem>
std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat& bgr);
namespace fs = std::filesystem;
//输入一个目录，返回该目录下所有文件的路径并且存储在一个vector中--是一个右值
std::vector<std::string> listFiles(const std::string& dir) {
    std::vector<std::string> out;
    //范围循环，遍历目录下的所有文件
    for (const auto& e : fs::directory_iterator(dir)) {
        //判断是否是一个普通文件，如果是就把路径存储到vector中
        if (e.is_regular_file())

            out.push_back(e.path().string());
    }
    return out;
}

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



std::vector<std::array<cv::Point2f, 4>> points;
std::vector<lightsv> ltss;
std::vector<cv::Mat> mats;
static void warpArmor(const cv::Mat& src, const std::array<cv::Point2f, 4>& kuang, cv::Mat& dst)
{
    const int S = 20;                      // 放大倍数：28 -> 560
    const cv::Point2f dstPts[4] = {
        cv::Point2f(0,            8 * S),  // 左上
        cv::Point2f(0,           20 * S),  // 左下
        cv::Point2f(28 * S - 1,  20 * S),  // 右下
        cv::Point2f(28 * S - 1,   8 * S)   // 右上
    };

    const cv::Mat R = cv::getPerspectiveTransform(kuang.data(), dstPts);
    cv::warpPerspective(src, dst, R, cv::Size(28 * S, 28 * S));

}


void findlight(cv::Mat& src ,cv::Mat& dst){
    points.clear(); ltss.clear(); mats.clear();
    std::vector<std::vector<cv::Point>> counter;
    cv::Mat gray,h,v,mask,a,vis;
    cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
    cv::threshold(gray, mask,190,  255,  cv::THRESH_BINARY);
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
            // if (ltss[j].width > ltss[k].width && ltss[j].length < ltss[k].length)
            //     continue;
            if(ltss[j].top.x >ltss[k].top.x)continue;//j一定在k的左边
            // if (MAX(ltss[j].angle,ltss[k].angle)-MIN(ltss[j].angle,ltss[k].angle) >=10)
            //     //这个我是真不知道怎么调这个参了...
            //     continue;
            const float lenMin = std::min(ltss[j].length, ltss[k].length);
            const float lenMax = std::max(ltss[j].length, ltss[k].length);
            const float lenRate = lenMin / lenMax;                    // (1) 长度比

            const cv::Point2f mj = (ltss[j].top + ltss[j].bottom) * 0.5f;   // 灯条中心
            const cv::Point2f mk = (ltss[k].top + ltss[k].bottom) * 0.5f;
            const float distRatio = cv::norm(mj - mk)
                                  / ((ltss[j].length + ltss[k].length) * 0.5f);   // (2) 中心距 ÷ 平均灯长

            const float linkAngle = std::atan2(std::fabs(mj.y - mk.y),
                                               std::fabs(mj.x - mk.x)) * 180.0f / CV_PI;   // (3) 中心连线倾角

            // 调参时打开：看真装甲板和错配各自的数值范围
            // std::cout << lenRatio << ' ' << distRatio << ' ' << linkAngle << '\n';

            if (lenRate < 0.6f) continue;
            if (distRatio < 1.2f || distRatio > 4.5f) continue;
            if (linkAngle > 50.0f) continue;

            if (MAX(ltss[j].angle,ltss[k].angle)-MIN(ltss[j].angle,ltss[k].angle) >=20)
                continue;
           
            std::array<cv::Point2f, 4> kuang  = {ltss[j].top,ltss[j].bottom,ltss[k].bottom,ltss[k].top};
            points.push_back(kuang);
        }
    }
}
void drawArmor(cv::Mat& img)
{
    for (size_t i = 0; i < points.size(); ++i) {
    // points[i] 顺序为 [左上, 左下, 右下, 右上]
    cv::Point q[4];
    for (int n = 0; n < 4; ++n)
        q[n] = cv::Point(cvRound(points[i][n].x), cvRound(points[i][n].y));
    const cv::Point* pts = q;
    const int npts = 4;
    cv::polylines(img, &pts, &npts, 1, true, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);

    //装甲板中心四个角点求平均
    cv::Point2f c = (points[i][0] + points[i][1] + points[i][2] + points[i][3]) * 0.25f;
    cv::circle(img, cv::Point(cvRound(c.x), cvRound(c.y)), 4,
            cv::Scalar(0, 255, 255), -1, cv::LINE_AA);
}

// 灯条端点：ltss[i].top / bottom
for (size_t i = 0; i < ltss.size(); ++i) {
    cv::circle(img, cv::Point(cvRound(ltss[i].top.x),    cvRound(ltss[i].top.y)),    3,
            cv::Scalar(255, 0, 255), -1, cv::LINE_AA);
    cv::circle(img, cv::Point(cvRound(ltss[i].bottom.x), cvRound(ltss[i].bottom.y)), 3,
            cv::Scalar(255, 0, 255), -1, cv::LINE_AA);
}
}

int main (){
    // std::vector<std::string> out = listFiles("imgs");
    // for (const auto& path : out) {
     
    //     cv::Mat img = cv::imread(path);
    //     if (img.empty()) {
    //         std::cerr << "未读到图像" << path << std::endl;
    //         continue;
    //     }
    //     cv::Mat dst;
    //     findlight(img, dst, false);
    //     cv::imshow("Image", img);
    //     cv::waitKey(0); // Wait for a key press to show the next image
    // }
    cv::VideoCapture cap(
        "videos/Video_20261220175315365.avi");            // 相对/绝对路径都行，但路径要真实存在
    if (!cap.isOpened()) {
        std::cerr << "打不开视频\n";
        return -1;
    }

    double fps   = cap.get(cv::CAP_PROP_FPS);          // 帧率
    int total    = (int)cap.get(cv::CAP_PROP_FRAME_COUNT);  // 总帧数
    int w = (int)cap.get(cv::CAP_PROP_FRAME_WIDTH);
    int h = (int)cap.get(cv::CAP_PROP_FRAME_HEIGHT);
    std::cout << fps << "fps, " << total << "帧, " << w << "x" << h << '\n';

    cv::Mat frame;
    for (const auto& path : listFiles("imgs")) {
        cv::Mat img = cv::imread(path);
        if (img.empty()) continue;
        auto res = Detect(img);
        std::cout << path << ": " << res.size() << " 块";
        for (const auto& q : res)
            std::cout << "  (" << q[0].x << "," << q[0].y << ") (" << q[1].x << "," << q[1].y << ") ("
                        << q[2].x << "," << q[2].y << ") (" << q[3].x << "," << q[3].y << ")";
        std::cout << '\n';
    }
    
    while (true)
    {
        
        if (!cap.read(frame)) break;     
        if (frame.empty()) continue;      

    
        cv::Mat dst(frame.size(), frame.type());
       
  
        findlight(frame, dst); 
        cv::Mat warp(560, 560, CV_8UC3, cv::Scalar(0));   // 没识别到时显示黑图
        if (!points.empty()) {
            for (int i= 0;i<points.size();i++) {
                warpArmor(frame, points[i], warp);
                cv::Rect roi(80, 0, 400, 560);
                cv::Mat digit = warp(roi);
                //这里插入判断数字
            
                }
        }
        
        drawArmor(frame);//演示用              
        cv::imshow("result", frame);
        
        if ((cv::waitKey(1) & 0xFF) == 27) break;       // ESC 退出
    }
    cap.release();

    
    return 0;
}