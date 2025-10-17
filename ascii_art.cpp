// ascii_art.cpp
// 自定义字符画生成器
//
// 编译示例:
//   g++ ascii_art.cpp -o ascii_art -std=c++11 -O2 -lm
//
// 运行示例:
//   ./ascii_art ./test.png 80 "@#*."
//   说明：用80列宽度和自定义字符集处理test.png
//
// 说明：本程序使用 stb_image 读取图片（需在同一目录放置 stb_image.h）。
// 在一个源文件中使用 stb_image 时，需要在包含前定义 STB_IMAGE_IMPLEMENTATION，例如在本文件顶部：
//   #define STB_IMAGE_IMPLEMENTATION
//   #include "stb_image.h"
//
// 支持格式：jpg, png（若 stbi_load 失败会提示错误）。

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <sstream>
#include <limits>

using std::string;
using std::vector;
using std::cout;
using std::cerr;
using std::endl;

// 加载图片（使用 stb_image）
// path: 图片路径
// imageData: 输出的原始像素数据（RGB或RGBA）
// imageWidth, imageHeight, imageChannels: 输出图片宽、高、通道数
// 返回 true 表示加载成功，false 表示失败（调用者将根据文件存在性或 stbi_load 结果判断错误类型）
bool loadImage(const string& path, vector<unsigned char>& imageData, int& imageWidth, int& imageHeight, int& imageChannels) {
    // 使用 stbi_load 读取文件（stbi_load 会返回 nullptr 表示失败）
    unsigned char* data = stbi_load(path.c_str(), &imageWidth, &imageHeight, &imageChannels, 0);
    if (!data) {
        return false;
    }
    // 将数据复制到 vector 中，方便管理
    size_t total = static_cast<size_t>(imageWidth) * static_cast<size_t>(imageHeight) * static_cast<size_t>(imageChannels);
    imageData.assign(data, data + total);
    // 释放 stb 内部分配的内存
    stbi_image_free(data);
    return true;
}

// 将彩色图像转换为灰度图像（忽略 alpha 通道）
// srcData: 原始像素数据（长度 = width * height * channels）
// width, height, channels: 原始图片信息
// gray: 输出灰度数据（每像素 0-255）
// 灰度计算：亮度 = 0.299*R + 0.587*G + 0.114*B
void convertToGray(const vector<unsigned char>& srcData, int width, int height, int channels, vector<unsigned char>& gray) {
    gray.resize(static_cast<size_t>(width) * static_cast<size_t>(height));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * channels;
            unsigned char r = srcData[idx + 0];
            unsigned char g = srcData[idx + 1];
            unsigned char b = srcData[idx + 2];
            // 计算亮度（浮点），再限制为 0-255，并转换为 unsigned char
            float lum = 0.299f * r + 0.587f * g + 0.114f * b;
            if (lum < 0.0f) lum = 0.0f;
            if (lum > 255.0f) lum = 255.0f;
            gray[y * width + x] = static_cast<unsigned char>(lum + 0.5f);
        }
    }
}

// 最近邻插值缩放灰度图像
// srcGray: 源灰度数据（width * height）
// srcW, srcH: 源宽高
// dstW, dstH: 目标宽高
// dstGray: 输出缩放后灰度数据（dstW * dstH）
void resizeGrayNearestNeighbor(const vector<unsigned char>& srcGray, int srcW, int srcH, int dstW, int dstH, vector<unsigned char>& dstGray) {
    dstGray.resize(static_cast<size_t>(dstW) * static_cast<size_t>(dstH));
    for (int y = 0; y < dstH; ++y) {
        // srcY = floor(y * srcH / dstH)
        int srcY = static_cast<int>( (static_cast<double>(y) * srcH) / dstH );
        if (srcY >= srcH) srcY = srcH - 1;
        for (int x = 0; x < dstW; ++x) {
            int srcX = static_cast<int>( (static_cast<double>(x) * srcW) / dstW );
            if (srcX >= srcW) srcX = srcW - 1;
            dstGray[y * dstW + x] = srcGray[srcY * srcW + srcX];
        }
    }
}

// 将灰度值映射为字符画行数组
// gray: 灰度数据（width * height）
// width, height: 宽高
// charset: 字符集，字符越靠前表示更“暗”（通常使用密集字符表示暗）
// 返回 vector<string>，每项为一行字符
vector<string> generateAscii(const vector<unsigned char>& gray, int width, int height, const string& charset) {
    vector<string> lines;
    int charsetLen = static_cast<int>(charset.size());
    lines.reserve(height);
    for (int y = 0; y < height; ++y) {
        string line;
        line.reserve(width);
        for (int x = 0; x < width; ++x) {
            unsigned char g = gray[y * width + x];
            // 将灰度 0-255 均匀映射到字符集中
            // 使用 index = g * charsetLen / 256 保证映射到 0..charsetLen-1
            int idx = (static_cast<int>(g) * charsetLen) / 256;
            if (idx < 0) idx = 0;
            if (idx >= charsetLen) idx = charsetLen - 1;
            line.push_back(charset[idx]);
        }
        lines.push_back(line);
    }
    return lines;
}

// 将字符画保存到文本文件
bool saveToFile(const string& filename, const vector<string>& lines) {
    std::ofstream ofs(filename);
    if (!ofs) return false;
    for (const auto& line : lines) {
        ofs << line << '\n';
    }
    return true;
}

// 打印用法
void printUsage(const char* progName) {
    cout << "用法: " << progName << " 图片路径 [宽度] [字符集]" << endl;
    cout << "  图片路径: 支持 jpg, png" << endl;
    cout << "  宽度: 可选，默认 100（正整数），例如 80" << endl;
    cout << "  字符集: 可选，默认 \"@%#*+=-:. \"" << endl;
    cout << "示例: " << progName << " ./test.png 80 \"@#*.\"" << endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    string imagePath = argv[1];

    // 解析宽度参数（可选）
    int defaultWidth = 100;
    int targetWidth = defaultWidth;
    if (argc >= 3) {
        // 尝试转换为整数
        try {
            long long w = std::stoll(argv[2]);
            if (w <= 0) {
                cout << "警告：宽度无效，使用默认值100" << endl;
                targetWidth = defaultWidth;
            } else {
                targetWidth = static_cast<int>(w);
            }
        } catch (...) {
            cout << "警告：宽度无效，使用默认值100" << endl;
            targetWidth = defaultWidth;
        }
    }

    // 解析字符集（可选）
    string charset = "@%#*+=-:. ";
    if (argc >= 4) {
        charset = argv[3];
        if (charset.empty()) {
            charset = "@%#*+=-:. ";
        }
    }

    // 1) 加载图片
    vector<unsigned char> imageData;
    int imageWidth = 0, imageHeight = 0, imageChannels = 0;

    // 先检查文件是否存在（以区分“文件不存在”与“stb 无法解码”）
    std::ifstream ifsTest(imagePath);
    if (!ifsTest.good()) {
        cerr << "错误：图片文件不存在或无法打开" << endl;
        return 1;
    }
    ifsTest.close();

    bool loaded = loadImage(imagePath, imageData, imageWidth, imageHeight, imageChannels);
    if (!loaded) {
        // 如果文件存在但加载失败，视为不支持的图片格式或解码失败
        cerr << "错误：不支持的图片格式（仅支持jpg、png）" << endl;
        return 1;
    }

    if (imageChannels < 3) {
        cerr << "错误：图片通道数小于3（需要 RGB 或 RGBA）" << endl;
        return 1;
    }

    // 忽略 alpha 通道（如果有）
    // 2) 转为灰度图
    vector<unsigned char> gray;
    convertToGray(imageData, imageWidth, imageHeight, imageChannels, gray);

    // 3) 计算缩放后的高度（按原图比例）
    // targetHeight = round(originalHeight * (targetWidth / originalWidth))
    if (targetWidth > imageWidth) {
        // 如果目标宽度大于原始宽度，可以选择不放大或放大；这里允许放大（nearest neighbor）
        // 但通常字符画放大会失真，仍按用户指定执行。
    }
    double scale = static_cast<double>(targetWidth) / static_cast<double>(imageWidth);
    int targetHeight = static_cast<int>( std::round(imageHeight * scale) );
    if (targetHeight <= 0) targetHeight = 1;

    // 4) 缩放灰度图（最近邻简化）
    vector<unsigned char> resizedGray;
    resizeGrayNearestNeighbor(gray, imageWidth, imageHeight, targetWidth, targetHeight, resizedGray);

    // 5) 生成字符画（映射灰度到字符集）
    vector<string> asciiLines = generateAscii(resizedGray, targetWidth, targetHeight, charset);

    // 6) 输出到控制台
    for (const auto& line : asciiLines) {
        cout << line << '\n';
    }

    // 7) 可选：保存到文件（交互式询问）
    cout << "\n是否保存到文本文件？输入文件名保存，或直接回车跳过: ";
    string outFilename;
    std::getline(std::cin, outFilename);
    if (!outFilename.empty()) {
        bool ok = saveToFile(outFilename, asciiLines);
        if (ok) {
            cout << "已保存到: " << outFilename << endl;
        } else {
            cerr << "保存失败: 无法写入文件 " << outFilename << endl;
        }
    } else {
        cout << "已跳过保存。" << endl;
    }

    return 0;
}
