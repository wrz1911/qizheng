#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace qizheng {

/// 庙旺七状态，顺序为垣、庙、旺、乐、喜、怒、殿。
///
/// 前六种是 GoodStar `dignity.json` 的宫支表状态；最后的“殿”是独立
/// 升殿状态，按星曜所在宿的宿度主是否为本星判定，不由该表提供。
enum class DignityState : std::uint8_t {
    Yuan,  // 垣
    Miao,  // 庙
    Wang,  // 旺
    Le,    // 乐
    Xi,    // 喜
    Nu,    // 怒
    Dian,  // 殿（升殿）
};

inline constexpr std::size_t kDignityStateCount = 7;

/// 一组庙旺状态。bit i 对应 `DignityState(i)`；同宫或同宿可有多个状态。
struct DignitySet {
    std::uint8_t states = 0;

    [[nodiscard]] constexpr bool
    contains(DignityState state) const noexcept {
        const std::size_t index = static_cast<std::size_t>(state);
        return index < kDignityStateCount &&
               (states &
                static_cast<std::uint8_t>(1u << index)) != 0;
    }

    [[nodiscard]] constexpr bool empty() const noexcept {
        return states == 0;
    }

    [[nodiscard]] constexpr std::uint8_t mask() const noexcept {
        return states;
    }

    friend constexpr bool operator==(DignitySet,
                                     DignitySet) noexcept = default;
};

/// 状态名称，如“垣”“庙”“怒”；无效枚举返回空串。
[[nodiscard]] std::string_view dignity_name(DignityState state) noexcept;

}  // namespace qizheng
