#pragma once

#include <string>

#include "libliui/core/canvas.hpp"

namespace qizheng::app {

/// 轮盘标签在窗口坐标中的命中矩形与点击提示文本。
///
/// 由页面绘制时按实际字体度量生成，供指针命中使用；不参与页面布局、
/// 视图模型或持久状态，并在下一次绘制时整批刷新。
struct WheelTipRegion {
    libliui::core::Rect rect{};
    std::string text;
};

}  // namespace qizheng::app
