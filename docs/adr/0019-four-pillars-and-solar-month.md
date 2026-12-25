# ADR-0019：四柱与节气月历法层

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：已实现 `qizheng::four_pillars`、公有
  `Pillar`/`FourPillars`/`FourPillarsOptions`、`qizheng.four_pillars`
  测试与 [SIZHU.md](../SIZHU.md)。
- 范围：领域层的四柱、节气月与晚子时历法口径；不改变星盘时间尺度、
  化曜/神煞输入结构或应用界面
- 承接：[ADR-0009](0009-huayao-and-nayin.md)、
  [ADR-0010](0010-shensha-tables-and-rules.md)、
  [ADR-0012](0012-app-rule-summary-and-explicit-pillars.md)、
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)、
  [ADR-0016](0016-western-astrology-and-chart-menu.md)

> 后续：应用内的“四柱用时”接入由
> [ADR-0020](0020-app-four-pillars-integration.md) 实现；领域层的输入
> 口径与晚子时规则不变。

## 背景

ADR-0009、ADR-0010 与 ADR-0012 明确把年柱、节气月支和时支作为显式输入，
当时没有四柱/节气月历法层。应用因此只能用命令行或键盘步进给出年柱/
月支，页头也标记“显式”，不能从民用日期时间得到完整四柱。

本项目已有 tyme4cpp 作为内部历法/纳音依赖（ADR-0009），其节气按北京
时间（UTC+8）计算，四柱模块同时提供子初换日与早晚子时两种日界实现。
同机奇门项目已经采用“输入本地民用时，不做真太阳时/时区换算”的既定
口径。本轮需要在不改变现有星盘计算与应用界面的前提下，先把四柱历法
做成可独立验证的领域层。

## 决定

1. 新增公共头 [four_pillars.hpp](../../include/qizheng/four_pillars.hpp)
   与实现 [four_pillars.cpp](../../src/four_pillars.cpp)，命名空间
   `qizheng`：

   - `Pillar{HeavenlyStem, EarthlyBranch}` 与
     `FourPillars{year, month, day, hour}`；
   - `four_pillars(CivilDateTime local_civil_time,
     FourPillarsOptions options = {})` 返回
     `std::expected<FourPillars, std::string>`；
   - `pillar_name` 返回“甲子”形式的名称；
   - 公共头不暴露 tyme 类型；实现内部使用 tyme4cpp 的
     `SolarTime`、`SixtyCycleHour`、`LunarHour` 与 `EightChar`。

2. 输入为**不带时区的地方民用时**；本层不做时区、夏令时或真太阳时
   换算。年柱以立春为界，月柱以十二节（不是中气）为界；节气时刻沿用
   tyme4cpp 的北京时间（UTC+8）口径。对非北京时区的输入，调用方需先
   转换到同一历法口径。输入秒以下截断为整秒，闰秒不接受。
3. 日柱按连续六十干支纪日；时柱按两小时时段和五鼠遁计算。晚子时提供
   两种规则：

   - `LateZiRule::NextDay`（默认，tyme4cpp 默认口径）：23:00 起为次日，
     日柱进为次日，时干按次日日干起；
   - `LateZiRule::SameDay`（早晚子时）：23:00–23:59 日柱仍为当日，时干
     按次日日干起，24:00 才换日柱。

4. 公开年份范围为 2..3000（`kFourPillarsMinYear`/`kFourPillarsMaxYear`）。
   `CivilDateTime` 的 time 层范围是 1..3000；tyme4cpp 在公元 1 年
   1 月 1–8 日会因内部太阳年 0 报错；1 月 9 日以后底层可以运行，但
   本层不从公元 1 年开始作承诺，后续若需支持应先扩展历法后端或在
   四柱层补特例。
5. 现有 `HuayaoInput`/`ShenshaInput` 仍只接受显式字段；调用方可以把
   `four_pillars` 的结果填入年柱/节气月支/时支，但本 API 不修改这两个
   结构和现有领域计算。`ChartRequest` 的时支与 `RuleInput` 的年柱/月支
   也保持原有契约。
6. 应用本轮不接入四柱历法层。现在的 `--utc`/`--ut1` 与可选的 TDB/UT1
   是星盘时间；四柱需要无歧义的地方民用时。应用后续必须显式增加该
   输入（或明确的时区口径），再决定是否由它替换现有显式年柱/月支/
   时支；在做出决定前仍保持 ADR-0012 的显式行为。
7. 测试使用公开命例与公开节气时刻，不用 tyme4cpp 自身作为唯一参考：
   1893-12-26 辰时（癸巳、甲子、丁酉、甲辰）、2025 立春/惊蛰附近的
   年/月柱切换、中气不换月、以独立 JDN 公式核对的连续 60 天日柱/时柱、
   两种晚子时规则、非法输入和年份边界。具体验证见 [SIZHU.md](../SIZHU.md)。

## 依据

- 用户要求回补七政四余的四柱/节气月，并保持现有应用与输入行为；
- [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md) 与
  [ADR-0018](0018-in-app-time-location-input.md) 的“不给隐藏时区/
  真太阳时”约束；
- 同机奇门项目的既有时间口径：直接用输入的本地时间，不做真太阳时或
  时区换算；
- tyme4cpp 的历法/四柱实现和其
  [回归报告](https://github.com/wrz1911/tyme4cpp/blob/main/docs/REGRESSION-TEST-REPORT.md)
  （节气按北京时间）；
- 公开命例与公开节气时刻，见 [SIZHU.md](../SIZHU.md) 的参考链接。

## 后果

- 领域层现在能从地方民用时得到完整四柱与节气月支；四柱/节气月不再
  是“尚未实现”的领域能力。
- 应用仍未接入：页头仍是显式年柱/月支/时支，`[`/`]`、`,`/`.` 行为不变；
  下一步需要先决定应用内本地民用时的输入与展示方式。
- 非北京时区的年/月柱边界仍需调用方先做口径转换；真太阳时、时区和
  夏令时仍未实现。
- 公元 1 年的时间边界被明确排除；如要扩展，需要处理 tyme4cpp 的相应
  历法边界。
- 没有修改 tyme4cpp，也没有增加新依赖；`qizheng_core` 继续私有链接
  tyme4cpp。

## 参考

- 本仓库 [SIZHU.md](../SIZHU.md)、[HUAYAO.md](../HUAYAO.md) 与
  [SHENSHA.md](../SHENSHA.md)；
- [four_pillars.hpp](../../include/qizheng/four_pillars.hpp)、
  [four_pillars.cpp](../../src/four_pillars.cpp) 与
  [four_pillars_test.cpp](../../tests/four_pillars_test.cpp)；
- [tyme4cpp](https://github.com/wrz1911/tyme4cpp) 的 `calendar`、
  `core` 公共头与 `docs/REGRESSION-TEST-REPORT.md`；
- [毛泽东出生时间与四柱节选](http://newbooks.lib.pku.edu.cn/bookdetail.jsp?bookid=559527)、
  [2025 立春](https://tv.cctv.cn/2025/02/02/VIDEsGqAejmQJxprTeOVGCtX250202.shtml)、
  [2025 惊蛰](https://tv.cctv.com/2025/03/05/VIDEV1paFc7Yxu3EwGb6T239250305.shtml)。
