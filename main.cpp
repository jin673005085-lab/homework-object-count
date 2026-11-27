#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>
#include <iterator>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

int main(int argc, char** argv) {
    if (argc < 2 || argc > 4) {
        std::cerr << "Usage: object_count <image> [dark|light] [min_area]\n";
        return 1;
    }
    const std::string polarity = argc >= 3 ? argv[2] : "dark";
    if (polarity != "dark" && polarity != "light") {
        std::cerr << "Polarity must be dark or light.\n";
        return 1;
    }
    double minArea = 100;
    try {
        if (argc == 4) minArea = std::stod(argv[3]);
        if (!(minArea > 0)) throw std::invalid_argument("area");
    } catch (const std::exception&) {
        std::cerr << "min_area must be a positive number.\n";
        return 1;
    }
#ifdef _WIN32
    int wideArgc = 0;
    wchar_t** wideArgv = CommandLineToArgvW(GetCommandLineW(), &wideArgc);
    if (!wideArgv || wideArgc < 2) {
        if (wideArgv) LocalFree(wideArgv);
        std::cerr << "Cannot read command line.\n";
        return 1;
    }
    std::ifstream file(std::filesystem::path(wideArgv[1]), std::ios::binary);
    LocalFree(wideArgv);
#else
    std::ifstream file(argv[1], std::ios::binary);
#endif
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), {});
    cv::Mat image = bytes.empty() ? cv::Mat() : cv::imdecode(bytes, cv::IMREAD_COLOR);
    if (image.empty()) {
        std::cerr << "Cannot read image: " << argv[1] << '\n';
        return 1;
    }
    cv::Mat gray, binary;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, gray, cv::Size(5, 5), 0);
    cv::threshold(gray, binary, 0, 255, cv::THRESH_OTSU |
        (polarity == "dark" ? cv::THRESH_BINARY_INV : cv::THRESH_BINARY));
    cv::morphologyEx(binary, binary, cv::MORPH_OPEN,
        cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));

    cv::Mat labels, stats, centroids;
    int n = cv::connectedComponentsWithStats(binary, labels, stats, centroids, 8);
    cv::Mat components = image.clone();
    int componentCount = 0;
    for (int i = 1; i < n; ++i) {
        if (stats.at<int>(i, cv::CC_STAT_AREA) < minArea) continue;
        ++componentCount;
        cv::Rect box(stats.at<int>(i, cv::CC_STAT_LEFT), stats.at<int>(i, cv::CC_STAT_TOP),
                     stats.at<int>(i, cv::CC_STAT_WIDTH), stats.at<int>(i, cv::CC_STAT_HEIGHT));
        cv::rectangle(components, box, cv::Scalar(0, 255, 0), 2);
    }
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binary.clone(), contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    cv::Mat outlines = image.clone();
    int contourCount = 0;
    for (const auto& contour : contours) {
        if (cv::contourArea(contour) < minArea) continue;
        ++contourCount;
        cv::drawContours(outlines, std::vector<std::vector<cv::Point>>{contour}, -1, cv::Scalar(0, 0, 255), 2);
    }
    std::cout << "Connected components: " << componentCount << "\nExternal contours: " << contourCount << '\n';
    cv::imshow("Binary", binary);
    cv::imshow("Connected components", components);
    cv::imshow("External contours", outlines);
    cv::waitKey(0);
    return 0;
}
