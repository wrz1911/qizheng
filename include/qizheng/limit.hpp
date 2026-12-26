#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <string>

#include "qizheng/life.hpp"

namespace qizheng {

/// 命宫以后十一段大限的段数。
inline constexpr std::size_t kLimitSegmentCount = kHouseCount - 1;

/// 命宫以后各段的顺序：相貌、福德、官禄、迁移、疾厄、夫妻、
/// 奴仆、男女、田宅、兄弟、财帛。
inline constexpr std::array<House, kLimitSegmentCount> kLimitHouseOrder = {
    House::Appearance, House::Fortune,  House::Career,
    House::Travel,     House::Health,   House::Spouse,
    House::Servants,   House::Children, House::Property,
    House::Siblings,   House::Wealth,
};

/// 大限起岁与命宫段内度数。
struct LimitStart {
    /// 命度在命宫内的度数：量天尺 360 度制，从命宫宫界量到命度。
    double degree_in_palace = 0.0;
    /// 走完命宫、进入相貌宫的虚岁。
    int first_age = 11;

    friend constexpr bool operator==(LimitStart,
                                     LimitStart) noexcept = default;
};

/// 大限十二段的虚岁区间段数（含命宫）。
inline constexpr std::size_t kLimitRangeCount = kHouseCount;

/// 大限一段的虚岁区间。区间为半开区间
/// `[start_age, end_age)`；年龄计数自出生为虚岁 1 岁起，
/// 因此 4.5 年的宫段可以出现 `81.5` 这样的半岁起岁。
struct LimitRange {
    House house = House::Life;
    double start_age = 1.0;
    double end_age = 1.0;

    friend constexpr bool operator==(LimitRange, LimitRange) noexcept =
        default;
};

/// 命宫以后各段的大限年数，顺序与 `kLimitHouseOrder` 一致。
[[nodiscard]] std::array<double, kLimitSegmentCount>
limit_years() noexcept;

/// 由命宫与命度求大限起岁。
///
/// 命度在命宫内的度数从 `shoushi-mansions` 的过宫度数在量天尺上的位置
/// 量起；起岁按 `11 + floor(度数 / 3)` 计算。这里的命度是量天尺上的
/// 连续位置，不使用古籍印刷盘“整数度取该古度正中”的读数约定。
/// 命度必须来自量天尺（`LifePoint::ruler_position_deg`）。
[[nodiscard]] std::expected<LimitStart, std::string>
limit_start(const LifePoint& life);

/// 由起岁生成含命宫的十二段大限虚岁区间。
///
/// 顺序为命宫、相貌、福德、官禄、迁移、疾厄、夫妻、奴仆、男女、
/// 田宅、兄弟、财帛。命宫段从虚岁 1 岁起，到 `first_age` 为止；
/// `first_age` 是走完命宫、进入相貌宫的虚岁，因此相貌段自该岁起。
/// 出命宫后各段按 `limit_years()` 的年数依次相加，半岁段不取整。
///
/// 这里只给出虚岁区间，不换算为公历年份或日期；行限度、顶度、顶星
/// 与流年也不在本函数范围内。`first_age` 小于 2 时返回错误。
[[nodiscard]] std::expected<std::array<LimitRange, kLimitRangeCount>,
                            std::string>
limit_ranges(const LimitStart& start);

/// 小限宫：以命宫为 1 岁，按黄道宫支方向每岁移一宫（宫支序号减一，
/// 相当于黄经每岁加 30°）。命宫无效或年龄小于 1 时返回空值。
///
/// 例如命宫在申时，1 岁为申、2 岁为未、3 岁为午；小限宫与大限的宫序
/// 不同，本函数不复用 `limit_ranges`。小限的月度细分（月限）不在本函数
/// 范围内。
[[nodiscard]] std::optional<EarthlyBranch>
small_limit_palace(EarthlyBranch life_palace, int age) noexcept;

/// 童限止岁（虚岁，含）：由命宫度按 `9 + 命宫度 / 3` 四舍五入得到。
/// Java 的 `getChildLimit(true)` 使用同一算式；本仓库的命宫度取
/// `LimitStart::degree_in_palace`，不是 Java 的 `life_sign_pos mod 30`。
/// 非有限或负数返回空值。
[[nodiscard]] std::optional<int>
child_limit_end_age(double degree_in_palace) noexcept;

/// 童限宫：按公开《星学大成》童限歌“一命二财三疾厄，四妻五福顺行流，
/// 六岁却从官禄起，看看移到命宫休”取宫序：命、财、疾厄、妻、福、官、
/// 迁、疾厄、妻、奴、男女、田宅、兄弟、财、命。十五岁以后仍回到命宫；
/// `age` 为虚岁，`age < 1` 或无效命宫返回空值。
[[nodiscard]] std::optional<EarthlyBranch>
child_limit_palace(EarthlyBranch life_palace, int age) noexcept;

/// 月限宫：按 Java `getMonthLimit` 的公式，以出生农历月、当前农历月和
/// 虚岁求宫。`current_lunar_month - birth_lunar_month` 为负时先加 12
/// 并改用 `age - 2` 作为位移，否则用 `age - 1`；再按黄经每宫 30°
/// 从命宫起取宫支。农历月参数为 1..12，闰月标记忽略（与 Java 的
/// 月数字段一致）；`age < 1`、无效命宫或月份越界返回空值。
[[nodiscard]] std::optional<EarthlyBranch>
month_limit_palace(EarthlyBranch life_palace, int age,
                   int birth_lunar_month,
                   int current_lunar_month) noexcept;

/// 一虚岁年内的飞限宫结果。大限区间可能以半岁交宫，例如 77 岁年跨过
/// 4.5 年宫段的 77.5 岁起点，此时同一虚岁年先落前宫的飞限、后落后宫的
/// 飞限，`second` 为后半年的宫支。
struct FlyLimit {
    EarthlyBranch first = EarthlyBranch::Zi;
    std::optional<EarthlyBranch> second;

    friend constexpr bool operator==(FlyLimit, FlyLimit) noexcept = default;
};

/// 飞限宫：按实际大限区间与当前大限宫的阴阳，从本宫起依次排列
/// “本、本、对、对、三合一、三合二”，每步一年，六年循环；换大限宫
/// 时重新从本宫起。阳宫先取顺行三合（宫支序号 +4），后取另一三合
/// （+8）；阴宫先取 +8，后取 +4。
///
/// `age` 为虚岁；返回该虚岁年 `[age, age+1)` 内的一个或两个飞限宫支。
/// 年内跨大限半岁边界时 `second` 存在；年龄不在大限区间内、命宫或
/// 年龄无效时返回空值。本函数只查表，不依赖星历、当前日期或大限年数
/// 之外的数据；月限、童限不在此处。
[[nodiscard]] std::optional<FlyLimit>
fly_limit_palace(EarthlyBranch life_palace,
                 const std::array<LimitRange, kLimitRangeCount>& ranges,
                 int age) noexcept;

}  // namespace qizheng
