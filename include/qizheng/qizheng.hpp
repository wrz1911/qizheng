#pragma once

#include <string_view>

namespace qizheng {

/// 当前库版本（骨架阶段；领域 API 尚未建立）。
[[nodiscard]] std::string_view version() noexcept;

}  // namespace qizheng
