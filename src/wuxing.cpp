#include "qizheng/wuxing.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

namespace qizheng {
namespace {

constexpr std::array<WuXing, kWuXingCount> kElementOrder = {
    WuXing::Wood,  WuXing::Fire, WuXing::Earth,
    WuXing::Metal, WuXing::Water,
};

[[nodiscard]] constexpr bool
valid_element(WuXing element) noexcept {
    return static_cast<std::size_t>(element) < kWuXingCount;
}

[[nodiscard]] constexpr bool
valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

[[nodiscard]] constexpr std::uint16_t
body_bit(ChartBody body) noexcept {
    return static_cast<std::uint16_t>(
        1u << static_cast<std::size_t>(body));
}

}  // namespace

std::string_view wuxing_relation_name(WuXingRelation relation) noexcept {
    switch (relation) {
        case WuXingRelation::En: return "恩";
        case WuXingRelation::Yong: return "用";
        case WuXingRelation::Chou: return "仇";
        case WuXingRelation::Nan: return "难";
    }
    return std::string_view{};
}

bool wuxing_generates(WuXing from, WuXing to) noexcept {
    if (!valid_element(from) || !valid_element(to)) {
        return false;
    }
    const auto next =
        (static_cast<std::size_t>(from) + 1) % kWuXingCount;
    return to == kElementOrder[next];
}

bool wuxing_overcomes(WuXing from, WuXing to) noexcept {
    if (!valid_element(from) || !valid_element(to)) {
        return false;
    }
    const auto target =
        (static_cast<std::size_t>(from) + 2) % kWuXingCount;
    return to == kElementOrder[target];
}

std::optional<WuXing>
chart_body_wuxing(ChartBody body) noexcept {
    switch (body) {
        case ChartBody::Mercury: return WuXing::Water;
        case ChartBody::Venus: return WuXing::Metal;
        case ChartBody::Mars: return WuXing::Fire;
        case ChartBody::Jupiter: return WuXing::Wood;
        case ChartBody::Saturn: return WuXing::Earth;
        case ChartBody::LuoHou: return WuXing::Fire;
        case ChartBody::JiDu: return WuXing::Earth;
        case ChartBody::YueBei: return WuXing::Water;
        case ChartBody::ZiQi: return WuXing::Wood;
        case ChartBody::Sun:
        case ChartBody::Moon:
            return std::nullopt;
    }
    return std::nullopt;
}

std::optional<WuXing>
life_palace_wuxing(EarthlyBranch life_palace) noexcept {
    switch (life_palace) {
        case EarthlyBranch::Zi:
        case EarthlyBranch::Chou:
            return WuXing::Earth;
        case EarthlyBranch::Yin:
        case EarthlyBranch::Hai:
            return WuXing::Wood;
        case EarthlyBranch::Mao:
        case EarthlyBranch::Xu:
            return WuXing::Fire;
        case EarthlyBranch::Chen:
        case EarthlyBranch::You:
            return WuXing::Metal;
        case EarthlyBranch::Si:
        case EarthlyBranch::Shen:
            return WuXing::Water;
        case EarthlyBranch::Wu:
        case EarthlyBranch::Wei:
            return std::nullopt;
    }
    return std::nullopt;
}

std::expected<WuXingRelationSet, std::string>
life_palace_wuxing_relations(EarthlyBranch life_palace) {
    if (!valid_branch(life_palace)) {
        return std::unexpected(
            "life palace wuxing: invalid earthly branch");
    }
    if (life_palace == EarthlyBranch::Wu) {
        WuXingRelationSet result;
        result.en = static_cast<std::uint16_t>(
            body_bit(ChartBody::Venus) |
            body_bit(ChartBody::Mercury));
        result.yong = static_cast<std::uint16_t>(
            body_bit(ChartBody::Mars) |
            body_bit(ChartBody::LuoHou));
        result.chou = static_cast<std::uint16_t>(
            body_bit(ChartBody::Saturn) |
            body_bit(ChartBody::JiDu));
        result.nan = static_cast<std::uint16_t>(
            body_bit(ChartBody::Jupiter) |
            body_bit(ChartBody::ZiQi));
        return result;
    }
    if (life_palace == EarthlyBranch::Wei) {
        WuXingRelationSet result;
        result.en = body_bit(ChartBody::Venus);
        result.yong = static_cast<std::uint16_t>(
            body_bit(ChartBody::Jupiter) |
            body_bit(ChartBody::ZiQi));
        result.chou = static_cast<std::uint16_t>(
            body_bit(ChartBody::Mars) |
            body_bit(ChartBody::LuoHou));
        result.nan = static_cast<std::uint16_t>(
            body_bit(ChartBody::Saturn) |
            body_bit(ChartBody::JiDu));
        return result;
    }
    const auto element = life_palace_wuxing(life_palace);
    if (!element) {
        return std::unexpected(
            "life palace wuxing: missing palace element");
    }
    WuXingRelationSet result;
    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        const auto star = static_cast<ChartBody>(index);
        const auto star_element = chart_body_wuxing(star);
        if (!star_element) {
            continue;
        }
        if (wuxing_generates(*star_element, *element)) {
            result.en = static_cast<std::uint16_t>(
                result.en | body_bit(star));
        }
        if (wuxing_generates(*element, *star_element)) {
            result.yong = static_cast<std::uint16_t>(
                result.yong | body_bit(star));
        }
        if (wuxing_overcomes(*element, *star_element)) {
            result.chou = static_cast<std::uint16_t>(
                result.chou | body_bit(star));
        }
        if (wuxing_overcomes(*star_element, *element)) {
            result.nan = static_cast<std::uint16_t>(
                result.nan | body_bit(star));
        }
    }
    return result;
}

}  // namespace qizheng
