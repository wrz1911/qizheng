#pragma once

#include <string_view>

#include "libliui/core/error.h"
#include "libliui/core/window.hpp"

namespace qizheng::app {

/// 把 LAP `input.inject` 的 JSON 事件注入窗口，走与真实输入相同的路径。
[[nodiscard]] libliui_result inject_lap_input(
    libliui::core::Window& window, std::string_view event_json);

}  // namespace qizheng::app
