# 四柱与节气月

四柱（年、月、日、时柱）与节气月历法由领域层 `qizheng::four_pillars`
提供，公共声明见 [four_pillars.hpp](../include/qizheng/four_pillars.hpp)，
实现见 [four_pillars.cpp](../src/four_pillars.cpp)。设计决定见
[ADR-0019](adr/0019-four-pillars-and-solar-month.md)。

应用现已通过“时间/地点”面板的“四柱用时（北京时间口径）”字段接入本
API；留空时仍使用显式年柱/月支/时支。应用接入决定见
[ADR-0020](adr/0020-app-four-pillars-integration.md)，界面口径见
[APP.md](APP.md)。

农历日期换算另由 `qizheng::lunar_day_text` 提供，见下节与
[ADR-0147](adr/0147-qizheng-center-lunar-date.md)；它只做民用日期到
农历日期的转换，不参与四柱换柱。

## 输入与时间口径

- 输入为 `qizheng::CivilDateTime`，表示**不带时区**的民用日期时间；
  支持年份 2..3000。
- 本层不做时区、夏令时或真太阳时换算。调用方应给出四柱计算所需的地方
  民用时；年/月柱的节气时刻由 tyme4cpp 提供，沿用该库的北京时间
  （UTC+8）口径。对非北京时区的输入，调用方需先转换到同一历法口径。
- 秒以下截断为整秒；`second` 必须是有限值且在 `[0, 60)` 内，闰秒不接受。
- 无效日期、非法月/时/分或其他历法错误以 `std::unexpected` 返回错误；
  公共函数不抛异常。

`tyme4cpp` 是仓库已有的 MIT 日历/纳音与章动依赖，公共头不暴露其类型；
本实现没有增加外部数据或新依赖。

## 年柱、月柱与节气月

- **年柱**以立春为界，不在公历 1 月 1 日或农历正月初一换年。
- **月柱**以十二节为界，分别从立春、惊蛰、清明、立夏、芒种、小暑、立秋、
  白露、寒露、立冬、大雪、小寒起寅、卯、辰、巳、午、未、申、酉、戌、亥、
  子、丑月；雨水、春分等中气不换月。月支即 `month.branch`，也就是
  `HuayaoInput`/`ShenshaInput` 所需的节气月支。
- 月柱天干按年干以五虎遁规则推出；年干、年支与月支的合法性由实现
  统一校验。

因此 `FourPillars::month` 直接给出节气月的干支；不需要再单独传入
`month_branch`。

## 日柱、时柱与晚子时

- 日柱按连续六十干支纪日；时支按两小时时段划分，23:00–00:59 为子时，
  01:00–02:59 为丑时，依此类推。
- 时干按日干以五鼠遁规则推出。
- 晚子时（23:00–23:59）有两种可选规则，由
  `FourPillarsOptions::late_zi` 选择：

| 规则 | 23:00–23:59 日柱 | 23:00–23:59 时干 | 说明 |
|---|---|---|---|
| `LateZiRule::NextDay`（默认） | 次日日柱 | 按次日日干起 | 子初换日；与 tyme4cpp 默认口径一致 |
| `LateZiRule::SameDay` | 当日日柱 | 按次日日干起 | 早晚子时；24:00 才换日柱 |

两种规则在 00:00 之后都使用新一天的日柱；差别只在 23:00–23:59 的子时。
`four_pillars` 的默认值是 `NextDay`。

## 公共 API

```cpp
#include "qizheng/four_pillars.hpp"

// 1893-12-26 08:30（地方民用时）：
// 癸巳年、甲子月、丁酉日、甲辰时。
const auto result =
    qizheng::four_pillars({1893, 12, 26, 8, 30, 0.0});
if (result) {
    const std::string year = qizheng::pillar_name(result->year);
    const std::string month = qizheng::pillar_name(result->month);
    const std::string day = qizheng::pillar_name(result->day);
    const std::string hour = qizheng::pillar_name(result->hour);
}

// 晚子时日柱按当日（早晚子时）：
const auto late_zi = qizheng::four_pillars(
    {2024, 2, 10, 23, 30, 0.0},
    qizheng::FourPillarsOptions{
        .late_zi = qizheng::LateZiRule::SameDay});
```

`FourPillars` 的四个字段均为 `Pillar{HeavenlyStem, EarthlyBranch}`；
`pillar_name` 返回“甲子”这类两字名称，任一枚举无效时返回空串。
解析成功后，年柱/月柱的干支与时柱地支可直接用于 `HuayaoInput` 与
`ShenshaInput`；两个输入结构本身仍保持纯显式字段（不直接调用历法层），
但领域层另提供四柱桥接 API（见 [ADR-0559](adr/0559-four-pillars-shensha-huayao-bridge.md)）：

- `shensha_input(const FourPillars&)` → `ShenshaInput`（年柱、节气月支、
  时支）；`shensha_at(civil, options = {})` 一步完成 `four_pillars` →
  `shensha_input` → `shensha`；
- `huayao_input(const FourPillars&, EarthlyBranch life_branch)` →
  `HuayaoInput`（`life_branch` 命宫支不属于四柱，必须显式传入，不用月支
  代替）；`huayao_at(civil, life_branch, options = {})` 一步完成
  `four_pillars` → `huayao_input` → `huayao`。

两者沿用 `four_pillars` 的全部时间口径与 2..3000 年范围；神煞与化曜均只用
年柱干支、节气月支及各自的时支/命宫支，因此晚子时 `LateZiRule` 不影响桥接
结果。应用侧在“四柱用时”启用时以命盘命宫支填充只读桥接视图字段与 LAP
`state.pillars_shensha_bridge(+_list)`、`state.pillars_huayao_bridge(+_list)`。

## 年份边界

`qizheng::time` 的 `CivilDateTime` 支持 1..3000；四柱 API 的公开年份
范围为 `kFourPillarsMinYear = 2` 到 `kFourPillarsMaxYear = 3000`。
限制原因：tyme4cpp 在公元 1 年 1 月 1–8 日会因内部太阳年 0 报错；
公元 1 年 1 月 9 日以后底层可以运行，但为避免只支持部分年份，本 API
不从公元 1 年开始作承诺。若后续需要支持公元 1 年，应先扩展 tyme4cpp
的历法边界或在四柱层补特例。

## 应用接入

应用的“时间/地点”面板含有“四柱用时（北京时间口径）”字段；启用后，
`four_pillars` 的年柱、节气月支与时柱驱动七政的活动年/月/时柱，页头显示
完整四柱。清空四柱用时并应用后，派生的年/月/时柱保留为显式输入。星盘
UTC/UT1 时刻仍是独立字段，不会被四柱用时换算。具体交互、快捷键锁定与
验证见 [APP.md](APP.md) 与 [ADR-0020](adr/0020-app-four-pillars-integration.md)。

## 农历日期

`include/qizheng/lunar.hpp` 与 `src/lunar.cpp` 提供：

```cpp
[[nodiscard]] std::optional<std::string>
lunar_day_text(const CivilDateTime& civil) noexcept;

[[nodiscard]] std::optional<std::string>
lunar_month_day_text(const CivilDateTime& civil) noexcept;

[[nodiscard]] std::optional<int>
lunar_month_number(const CivilDateTime& civil) noexcept;
```

它只使用民用日期的年、月、日，按 tyme4cpp 的 `SolarTime` →
`LunarDay` 返回“农历乙巳年十月初二”“农历癸卯年闰二月初一”等文本；
支持 2..3000 年，非法日期或转换失败返回空值且不抛异常。函数不做
时区、夏令时、真太阳时或 UTC/UT1 换算，日界由调用方给出的民用日期
决定。应用以星盘时刻的 UT1 民用日期作为该日期，在七政中心提示末尾
显示 UT1 日期时间与农历日期；以本机本地当前日期显示今日行、当前虚岁
与中心提示当前块（ADR-0151、ADR-0152）。`lunar_month_day_text` 返回
同一民用日期的农历月名加日名，不含“农历”和年，如“十一月十八”
“十二月廿三”“闰二月初一”；范围与非法日期口径同 `lunar_day_text`，
供中心提示当前块显示农历月日（ADR-0154）。
`lunar_month_number` 返回同一民用日期的农历月数字（1..12，闰月按同月
数字处理）；当前虚岁月限另由本机当前农历月与出生农历月计算，见
[ADR-0148](adr/0148-qizheng-month-limit.md)。口径见
[ADR-0147](adr/0147-qizheng-center-lunar-date.md)。

## 验证

`qizheng.four_pillars` 测试覆盖：

- 公开命例：1893-12-26 08:30 的癸巳、甲子、丁酉、甲辰；
- 2025 立春（北京时间 22:10）前后的年柱/月柱变化：
  22:05 为甲辰年丁丑月，22:15 为乙巳年戊寅月；
- 2025 惊蛰（北京时间约 16:07）前后的月柱变化：
  16:05 仍为戊寅月，16:10 为乙巳年己卯月；
- 2025-02-20 已过雨水但未到惊蛰，仍为戊寅月；
- 2025-08-01 12:00 的完整四柱，以及以 JDN 公式独立核对的连续 60 天
  日柱/午时柱；
- 晚子时 `NextDay`/`SameDay` 两规则、秒以下截断、合法年份边界和非法
  日期、非法时分秒、闰秒、非有限秒的拒绝；
- 测试用 1893 年丁酉日独立校验干支日公式的历元常数。
- 农历日期：2025-11-21（含 23:59:59）为“农历乙巳年十月初二”，
  2025-01-28/2025-01-29 分别为甲辰年十二月廿九与乙巳年正月初一，
  2024-02-10 为甲辰年正月初一，2023-03-22 为癸卯年闰二月初一；
  1 年、13 月、2 月 30 日、0 日返回空值；2 年和 3000 年边界可转换。
- 农历月日：2025-11-21→“十月初二”、2025-01-28→“十二月廿九”、
  2025-01-29→“正月初一”、2024-02-10→“正月初一”、
  2023-03-22→“闰二月初一”、2026-02-10→“十二月廿三”、
  2026-12-26→“十一月十八”；非法日期返回空值。
- 农历月数字：2025-11-21→10、2023-03-22（闰二月）→2、
  2026-12-26→11；非法日期返回空值。

独立参考：

- 毛泽东出生时间 1893-12-26 08:30（辰时）：
  [韶山市人民政府](http://shaoshan.gov.cn/11679/11548/content_763642.html)；
- 四柱“癸巳年、甲子月、丁酉日、甲辰时”：
  [《一篇读罢头飞雪重读毛泽东》节选](http://newbooks.lib.pku.edu.cn/bookdetail.jsp?bookid=559527)；
- 2025 立春 2 月 3 日 22:10（北京时间）：
  [央视网](https://tv.cctv.cn/2025/02/02/VIDEsGqAejmQJxprTeOVGCtX250202.shtml)；
- 2025 惊蛰 3 月 5 日 16:07（北京时间）：
  [央视网](https://tv.cctv.com/2025/03/05/VIDEV1paFc7Yxu3EwGb6T239250305.shtml)。

节气实现的精度与验证记录见 [tyme4cpp](https://github.com/wrz1911/tyme4cpp)
的 `docs/REGRESSION-TEST-REPORT.md`；本仓库没有修改该库，只按私有依赖
调用其历法/四柱接口。

## 尚未实现

- 非北京时区的节气边界偏移、时区/夏令时、真太阳时与城市库；当前四柱
  历法沿用 tyme4cpp 的北京时间口径；应用内星盘时刻与四柱用时仍是两个
  独立输入。
- 单独的通用节气查询 API、大运/流年等其他历法功能；本文件只覆盖
  四柱、节气月与农历日期换算。
- 公元 1 年的时间边界；见“年份边界”。
