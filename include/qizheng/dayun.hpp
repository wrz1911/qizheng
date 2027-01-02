#pragma once

// 八字大运：起运顺逆与数节（论节不论气）、三日一岁折算与大运干支序列。
// 规则依据《三命通会·论大运》（《古今图书集成》艺术典卷598 公版原文）与
// 《醉醒子》折除口诀；起运节气精确交接时刻由 ADR-0573 `solar_term_interval_at`
// 提供（星历太阳地心视黄经驱动）。本模块只算运限干支与折算年龄及显式参数化
// 的线性比例 TDB 映射，不混入古法农历闰月退还规则，不做命理吉凶解释。

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <vector>

#include "qizheng/four_pillars.hpp"
#include "qizheng/solar_terms.hpp"

namespace qizheng {

/// 大运起运所用性别（决定阳男/阴女顺逆；显式输入，不猜测）。
enum class DaYunGender : std::uint8_t {
    Male = 0,
    Female = 1,
};

/// 大运行进方向。
enum class DaYunDirection : std::uint8_t {
    Forward = 0,  ///< 顺行：从月柱下一干支起，数未来“节”
    Reverse = 1,  ///< 逆行：从月柱上一干支起，数已往“节”
};

[[nodiscard]] std::string_view
dayun_direction_name(DaYunDirection direction) noexcept;

[[nodiscard]] std::string_view dayun_gender_name(DaYunGender gender) noexcept;

/// 一步大运（十年一运）的干支、折算起止年龄与比例映射 TDB 起止儒略日。
///
/// `start_jd_tdb`/`end_jd_tdb` 采用显式线性比例映射
/// `jd_birth_tdb + age_years * year_days`（参数 `year_days` 默认 365.2422
/// 回归年长，调用方可覆盖），只作时间轴参考；相邻两步的 `end_jd_tdb` 与
/// 下一步 `start_jd_tdb` 严格相等。传统农历实历加日月与闰月退还古法不在
/// 本结构中给出。
struct DaYunStep {
    int index = 1;  ///< 第几步大运（从 1 起）
    Pillar pillar{};  ///< 本步干支（顺/逆自月柱相邻六十甲子项推出）
    double start_age_years = 0.0;  ///< 起运折算岁（起运折算年数 + 10*(index-1)）
    double end_age_years = 0.0;    ///< 结束折算岁（start + 10）
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
};

/// 八字大运起运与序列结果。
struct DaYunChart {
    DaYunGender gender = DaYunGender::Male;
    HeavenlyStem year_stem = HeavenlyStem::Jia;
    Pillar month_pillar{};  ///< 起排大运的生月干支（月柱）
    DaYunDirection direction = DaYunDirection::Forward;
    double jd_birth_tdb = 0.0;
    SolarTermMoment anchor_jie{};  ///< 顺行取 next_jie、逆行取 previous_jie
    double interval_days = 0.0;    ///< 出生至起运节的非负实距天数（保留小数）
    /// 精确折算年数 `interval_days / 3.0`（三日折一岁）。
    double folded_years = 0.0;
    /// 按 1 折算岁 = 360 折算日、1 折算月 = 30 折算日拆分的整岁/月/日
    /// （由整数折算日部分 `floor(interval_days * 120)` 整除拆分，恒满足
    /// `0 <= folded_months <= 11`、`0 <= folded_days <= 29`）。
    int folded_years_whole = 0;
    int folded_months = 0;
    int folded_days = 0;
    /// 不足一折算日的小数折算日余量（[0, 1)）。
    double folded_fractional_days = 0.0;
    /// 比例映射参数（TDB 天/折算岁）。
    double year_days = 365.2422;
    std::vector<DaYunStep> steps;
};

/// 由出生 TDB 儒略日、年干、月柱干支、性别求八字大运。
///
/// 规则（《三命通会》公版原文核对）：
/// - 年干甲、丙、戊、庚、壬为阳干，乙、丁、己、辛、癸为阴干；阳男阴女顺行、
///   阴男阳女逆行（等价判定 `forward = (yang_stem == (gender == Male))`）；
/// - 顺行数出生时刻之后最近的未来“节”（`next_jie`，严格晚于出生时刻），
///   逆行数不晚于出生时刻的上一“节”（`previous_jie`）；只用十二节（立春、惊蛰、
///   清明、立夏、芒种、小暑、立秋、白露、寒露、立冬、大雪、小寒），**论节不论气**；
/// - 实距天数 `interval_days` 按三日一岁折算：`folded_years = interval_days / 3`；
///   折算日数 `interval_days * 120`（3 天 = 360 折算日 = 1 岁，1 天 = 120 折算日
///   = 4 个月，一时辰 1/12 天 = 10 折算日，与原典“五日三时→六百三十日→一岁奇
///   九月”“多一时零一旬”算例一致）；
/// - 大运干支从月柱六十甲子序 `m_idx` 起，第 `k` 步（k=1..step_count）取
///   `((m_idx ± k) mod 60 + 60) mod 60` 项（顺加逆减），每步十年。
///
/// 前提：出生时刻的公历 UT1 年份在 `solar_term_interval_at` 支持范围
/// 1583..3000 内且在 provider 星历覆盖范围内；`month_pillar` 必须为六十甲子
/// 合法配对（用 `sixty_cycle_index` 校验）；`step_count` 0..36（默认 8，0 表示
/// 只算起运不展开运步）；`year_days` 有限且 > 0。错误前缀 `dayun: `。
/// 不修改 `Chart`，不做命理判断，不混入古法农历闰月退还。见 ADR-0574。
[[nodiscard]] std::expected<DaYunChart, std::string>
dayun(const EphemerisProvider& provider, double jd_birth_tdb,
      HeavenlyStem year_stem, Pillar month_pillar, DaYunGender gender,
      std::size_t step_count = 8, double year_days = 365.2422);

}  // namespace qizheng
