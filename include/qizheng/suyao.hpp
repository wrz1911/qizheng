#pragma once

// 《文殊师利菩萨及诸仙所说吉凶时日善恶宿曜经》（简称《宿曜经》，唐不空译、杨景风注）
// 正文二十七宿（不含牛宿）三九关系、月望宿与农历日值日宿/本命宿计算。
//
// 明确口径边界（原典校对结论，见 ADR-0581）：
// - 采用经内正文「二十七宿（除牛宿）+ 月名望宿 + 加十三略算/逆顺数」体系。
//   原书另附有含牛宿的二十八宿《大唐月建图》，与本体系不是同一套配宿表，本模块不混用。
// - 本命宿即生日当天的二十七宿值日宿（原书：「以定人所生日，为宿直，为命宿」）。
// - 原书正文按月名望宿组织十二月，未给出现代农历闰月的统一配宿规则；因此闰月输入
//   显式返回错误（调用方可按自己的流派规则先换算月日后再调用）。
// - 只返回确定性的宿序、三九关系类别与押宿方向，不做吉凶宜忌断语（原书不同传本对
//   业宿吉凶与「五善」是否含安宿存在异文，且吉凶非天文确定性事实）。

#include <array>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/time.hpp"

namespace qizheng {

/// 二十七宿总数（不含牛宿）。
inline constexpr int kSuyaoMansionCount = 27;

/// 二十七宿固定环序索引合法性（0=角, 1=亢, …, 26=轸）。
[[nodiscard]] bool is_valid_suyao_mansion(int mansion_index) noexcept;

/// 二十七宿单字名称（0 角、1 亢、2 氐、3 房、4 心、5 尾、6 箕、7 斗、8 女、9 虚、
/// 10 危、11 室、12 壁、13 奎、14 娄、15 胃、16 昴、17 毕、18 觜、19 参、20 井、
/// 21 鬼、22 柳、23 星、24 张、25 翼、26 轸）；非法索引返回空串。
[[nodiscard]] std::string_view suyao_mansion_name(int mansion_index) noexcept;

/// 按宿名单字查二十七宿索引（如「氐」返回 2）；非二十七宿名（含「牛」）返回 `std::nullopt`。
[[nodiscard]] int suyao_mansion_index_from_name(std::string_view name) noexcept;

/// 三九关系十一类（命、业、胎 + 荣衰安危成坏友亲八类）。
enum class SuyaoRelation : std::uint8_t {
    Ming,    ///< 命宿（初九第 1）
    Ye,      ///< 业宿（二九第 1）
    Tai,     ///< 胎宿（三九第 1）
    Rong,    ///< 荣宿（各九第 2）
    Shuai,   ///< 衰宿（各九第 3）
    An,      ///< 安宿（各九第 4）
    Wei,     ///< 危宿（各九第 5）
    Cheng,   ///< 成宿（各九第 6）
    Huai,    ///< 坏宿（各九第 7）
    You,     ///< 友宿（各九第 8）
    Qin,     ///< 亲宿（各九第 9）
};

/// 三九关系名称（「命宿」「业宿」「胎宿」「荣宿」…「亲宿」）；未知枚举返回空串。
[[nodiscard]] std::string_view suyao_relation_name(SuyaoRelation relation) noexcept;

/// 一项三九关系结果。
struct SuyaoRelationEntry {
    int target_mansion = 0;            ///< 目标宿索引（0..26）
    SuyaoRelation relation = SuyaoRelation::Ming;
    int offset = 0;                    ///< 相对本命宿顺数偏移 0..26
    int row = 1;                       ///< 第几九行：1（一九）、2（二九）或 3（三九）
    int position_in_row = 1;           ///< 该行内第几位：1..9
};

/// 本命宿 `ben_ming_mansion` 押目标宿 `other_mansion` 的三九关系
/// （即“彼人命宿押我何宿 / 我命宿押彼人何宿”的单向查询；方向不同结果一般不同）。
/// 参数越界时返回带 `suyao: ` 前缀的错误。
[[nodiscard]] std::expected<SuyaoRelationEntry, std::string>
suyao_relation_between(int ben_ming_mansion, int other_mansion);

/// 本命宿的完整三九表（27 项，按顺数偏移 k=0..26 排列；首项恒为命宿，第 10 项为业宿，
/// 第 19 项为胎宿）。本命宿越界返回带 `suyao: ` 前缀的错误。
[[nodiscard]] std::expected<std::array<SuyaoRelationEntry, 27>, std::string>
suyao_three_nine_table(int ben_ming_mansion);

/// 农历正月至十二月的十五日望宿索引（杨景风注明“唐之正月”至“唐之十二月”）：
/// 正月翼(25)、二月角(0)、三月氐(2)、四月心(4)、五月箕(6)、六月女(8)、七月室(11)、
/// 八月娄(14)、九月昴(16)、十月觜(18)、十一月鬼(21)、十二月星(23)。
/// `lunar_month` 不在 1..12 返回带 `suyao: ` 前缀的错误。
[[nodiscard]] std::expected<int, std::string>
suyao_wang_mansion(int lunar_month);

/// 农历日值日宿（逆顺数法）：从该月十五日望宿起，十五日前逆数 `(15 - day)` 步、
/// 十五日后顺数 `(day - 15)` 步，即 `(wang + day - 15) mod 27`。
/// `lunar_month` 须在 1..12、`lunar_day` 须在 1..30（仅校验表列合法性，不判断该年该月
/// 实际是否有 30 日）；`is_leap_month=true` 因原书无统一闰月规则而显式返回错误。
/// 错误均带 `suyao: ` 前缀。
[[nodiscard]] std::expected<int, std::string>
suyao_lunar_day_mansion(int lunar_month, int lunar_day, bool is_leap_month = false);

/// 农历日值日宿的原书「加十三略算法」独立实现：把望宿算作第 1 个，顺数 `lunar_day + 13`
/// 个（即前进 `lunar_day + 12` 步），与逆顺数法数学恒等，用于交叉验证。错误规则同上。
[[nodiscard]] std::expected<int, std::string>
suyao_lunar_day_mansion_jia13(int lunar_month, int lunar_day, bool is_leap_month = false);

/// 农历生日所属本命宿：即该农历生日当天的二十七宿值日宿。
[[nodiscard]] std::expected<int, std::string>
suyao_birth_mansion(int lunar_month, int lunar_day, bool is_leap_month = false);

/// 由公历民用日期求农历生日对应的本命宿（底层用 tyme 农历历算，日界按民用日 12:00
/// 取值以避免子时日界歧义，年份支持 2..3000；公共接口不暴露 tyme 类型）。
struct SuyaoCivilBirth {
    int lunar_month = 1;
    int lunar_day = 1;
    bool is_leap_month = false;
    int mansion_index = 0;
};

[[nodiscard]] std::expected<SuyaoCivilBirth, std::string>
suyao_birth_mansion_from_civil(const CivilDateTime& civil);

}  // namespace qizheng
