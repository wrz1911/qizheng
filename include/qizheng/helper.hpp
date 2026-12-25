#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/chart.hpp"

namespace qizheng {

/// 恩、难两种关系。
enum class HelperKind : std::uint8_t {
    En,   // 恩
    Nan,  // 难
};

inline constexpr std::size_t kHelperKindCount = 2;

/// 本星的恩星与难星集合。位 i 对应 `ChartBody(i)`。
struct HelperSet {
    std::uint16_t en = 0;
    std::uint16_t nan = 0;

    [[nodiscard]] constexpr std::uint16_t
    mask(HelperKind kind) const noexcept {
        switch (kind) {
            case HelperKind::En: return en;
            case HelperKind::Nan: return nan;
        }
        return 0;
    }

    [[nodiscard]] constexpr bool contains(HelperKind kind,
                                          ChartBody star) const noexcept {
        const auto index = static_cast<std::size_t>(star);
        return index < kChartBodyCount &&
               (mask(kind) &
                static_cast<std::uint16_t>(1u << index)) != 0;
    }

    [[nodiscard]] constexpr bool empty(HelperKind kind) const noexcept {
        return mask(kind) == 0;
    }

    friend constexpr bool operator==(HelperSet,
                                     HelperSet) noexcept = default;
};

/// 关系名称：“恩”或“难”；无效枚举返回空串。
[[nodiscard]] std::string_view helper_name(HelperKind kind) noexcept;

/// 某星曜的恩、难集合。
///
/// 日、月、水、金、火、木、土直接查表；四余随正曜：
/// 水之余孛、木之余炁、火之余罗、土之余计。原表未列出的关系保持为空，
/// 不从其他关系反推。
[[nodiscard]] std::expected<HelperSet, std::string>
helper_set(ChartBody star);

}  // namespace qizheng
