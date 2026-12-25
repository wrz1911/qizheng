#include "qizheng/helper.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "goodstar_helpers.inc"

namespace qizheng {
namespace {

constexpr std::array<ChartBody, 7> kHelperBaseBodies = {
    ChartBody::Sun,     ChartBody::Moon,    ChartBody::Mercury,
    ChartBody::Venus,   ChartBody::Mars,    ChartBody::Jupiter,
    ChartBody::Saturn,
};

[[nodiscard]] bool valid_body(ChartBody body) noexcept {
    return static_cast<std::size_t>(body) < kChartBodyCount;
}

[[nodiscard]] ChartBody helper_base(ChartBody body) noexcept {
    switch (body) {
        case ChartBody::LuoHou: return ChartBody::Mars;
        case ChartBody::JiDu: return ChartBody::Saturn;
        case ChartBody::YueBei: return ChartBody::Mercury;
        case ChartBody::ZiQi: return ChartBody::Jupiter;
        default: return body;
    }
}

[[nodiscard]] std::size_t base_index(ChartBody base) noexcept {
    for (std::size_t index = 0; index < kHelperBaseBodies.size();
         ++index) {
        if (kHelperBaseBodies[index] == base) {
            return index;
        }
    }
    return kHelperBaseBodies.size();
}

}  // namespace

std::string_view helper_name(HelperKind kind) noexcept {
    switch (kind) {
        case HelperKind::En: return "恩";
        case HelperKind::Nan: return "难";
    }
    return std::string_view{};
}

std::expected<HelperSet, std::string>
helper_set(ChartBody star) {
    if (!valid_body(star)) {
        return std::unexpected("invalid chart body");
    }
    const std::size_t index = base_index(helper_base(star));
    if (index >= kHelperBaseBodies.size()) {
        return std::unexpected("missing helper base star");
    }
    HelperSet result;
    result.en = detail::kHelperEnMasks[index];
    result.nan = detail::kHelperNanMasks[index];
    return result;
}

}  // namespace qizheng
