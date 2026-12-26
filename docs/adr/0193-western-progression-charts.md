# ADR-0193：西洋次限与三限推运盘领域构建

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增
  `include/qizheng/western_progressions.hpp`、
  `src/ephemeris/western_progressions.cpp`、
  `SecondaryProgressionChart`、`TertiaryProgressionChart`、
  `build_secondary_progression_chart` 与
  `build_tertiary_progression_chart`；实现属于
  `qizheng_ephemeris`；不修改 `Chart`、既有时间键、应用界面、LAP 或
  截图
- 范围：`include/qizheng/western_progressions.hpp`、
  `src/ephemeris/western_progressions.cpp`、`CMakeLists.txt`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`、
  [ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0044](0044-western-converse-progression.md)、
  [ADR-0175](0175-western-tertiary-progression-time-key.md)；不引入
  星历数据、依赖、盘种结构或 UI 选择器
- 承接：[ADR-0033](0033-western-secondary-progression.md)（次限时间键）、
  [ADR-0044](0044-western-converse-progression.md)（逆向次限）、
  [ADR-0175](0175-western-tertiary-progression-time-key.md)（三限 T I
  时间键）、[ADR-0016](0016-western-astrology-and-chart-menu.md) 与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 5 域“三限”
- 决定：在既有次限/三限时间键上增加领域盘构建；按推进时刻重算完整
  `Chart`，保留本命地点与 `ChartOptions`，不接入应用盘种或 LAP

## 背景

[ADR-0033](0033-western-secondary-progression.md) 与
[ADR-0044](0044-western-converse-progression.md) 已提供次限时间键，
[ADR-0175](0175-western-tertiary-progression-time-key.md) 已提供三限
T I 时间键，[ADR-0189](0189-western-tertiary-progression-range-search.md)
已提供三限→本命精确相位搜索。[第三方功能缺口对照](../THIRD-PARTY-GAP.md)
第 5 域仍列“无三限盘种、页面”，第 11 项也列“三限盘种未做”。

现有应用层在次限推运视图中已经自行完成同样的盘构建：把推进 TDB 换算
为 UT1/TT，再以本命地点与本命 `ChartOptions` 调用 `build_chart`；
三限尚无对应的领域或应用盘构建。若调用方（应用盘种、LAP 或搜索之外的
推运显示）各自重复这段逻辑，容易出现年龄为 0 时 ΔT 往返差异、选项
来源不一致或只复制本命星体而不重算宫位的问题。

本仓库已有 `build_chart`（按 provider 在给定 TDB/UT1/TT 与地点/选项下
重算星体、速度、角度、宫头、落宫与相位）与
`tt_jd_from_tdb`/`ut1_jd_from_tdb`（由推进 TDB 反算 UT1/TT）。本轮把
这段组合收进 `qizheng_ephemeris` 的领域 API，明确零岁、逆向、选项
复制与错误边界；应用界面不改。

## 决定

1. 新增 `SecondaryProgressionChart { moment; chart; }` 与
   `TertiaryProgressionChart { moment; chart; }`。`moment` 为对应时间键
   的 `SecondaryProgressionMoment`/`TertiaryProgressionMoment`，`chart`
   为在推进时刻重建的完整 `Chart`。
2. 新增：
   - `build_secondary_progression_chart(provider, natal, target_jd_tdb, options = {})`；
   - `build_tertiary_progression_chart(provider, natal, target_jd_tdb, options = {})`。
   选项分别为 `SecondaryProgressionOptions` 与
   `TertiaryProgressionOptions`；`allow_converse` 的默认拒绝与显式
   允许逆向语义沿用既有时间键。
3. 目标 `target_jd_tdb` 须有限。先调用对应时间键得到
   `progressed_jd_tdb` 与年龄；年龄恰为 0
   （`age_years == 0` / `age_months == 0`）时，推进盘的 UT1/TT 直接沿用
   本命 `ChartRequest` 的 UT1/TT，避免由 TDB 反算再往返产生的误差；
   其余情况由 `progressed_jd_tdb` 调用 `ut1_jd_from_tdb` 与
   `tt_jd_from_tdb` 反算 UT1/TT。
4. 以 `ChartRequest{progressed_jd_tdb, progressed_ut1, progressed_tt,
   natal.request.location, natal.request.options}` 调用 `build_chart`。
   因此本命地点、宫制与相位容许度保持本命请求的设置，星体位置/速度、
   上升/中天、宫头、落宫与盘内相位按推进时刻重算。
5. 只读取 `natal.request` 的时间、地点与 `ChartOptions`，不读取本命盘
   已算出的星体、宫头或相位；不修改 `natal`。本函数不生成三限→本命
   相位搜索事件（由 ADR-0189 提供），也不构建次限/三限搜索面板。
6. 目标非有限、时间键返回错误、UT1/TT 换算失败、provider 失败或
   `build_chart` 失败时返回错误；错误分别带 `secondary progression
   chart` 或 `tertiary progression chart` 上下文。时间键的默认拒绝
   逆向目标错误、非法时间键选项与逆向路径均按原语义返回。
7. 不实现：主限、太阳弧、返照、T II/minor/quaternary 推运、应用盘种
   菜单/页面、LAP、解释文本、时区/城市库或其他地点/选项覆盖；不改变
   既有次限、三限时间键、相位搜索或 `Chart` 结构。

## 边界

- 推进盘的观测地点与 `ChartOptions` 固定取本命请求；本轮不提供单独的
  迁移地点或盘选项覆盖，调用方若需别的地点/选项须自行构造推进时刻与
  `ChartRequest` 并调用 `build_chart`。
- 零岁判断采用时间键返回的年龄恰为 0：这使目标等于本命时推进盘的
  UT1/TT 与本命请求逐位一致，避免 ΔT 年会表往返；目标与本命仅差
  极小时则按正常 TDB→UT1/TT 换算。
- 结果盘是推进时刻的真实星盘（含盘内相位），不是三限→本命相位搜索
  结果；搜索事件仍由 `find_tertiary_progression_aspects` 单独提供。
- 领域层仍不处理民用时区、夏令时或本地日期；目标时刻须由调用方以
  TDB 儒略日给出。

## 验证

1. 真实 DE440s：以本命盘（Equal 宫制、六合容许度 3°）调用
   `build_secondary_progression_chart`，核对 `moment` 与
   `secondary_progression_moment` 一致、推进 TDB/UT1/TT 与换算函数
   一致、本命地点与 `ChartOptions` 被复制，且结果盘与在推进时刻直接
   调用 `build_chart` 相同；零岁盘沿用本命 UT1/TT 并与本命盘相同；
   默认拒绝逆向、`allow_converse=true` 得负年龄与更早盘；自定义
   `days_per_year=0.5` 的 `moment` 与盘请求一致；覆盖非有限目标、
   非法时间键选项与 provider 失败。
2. 真实 DE440s：对
   `build_tertiary_progression_chart` 做同样核对（T I 时间键、零岁、
   逆向、`days_per_month=0.5`、非法 `month_days`、非有限目标与
   provider 失败）。
3. 三套构建零警告、CTest（18/18、19/19、19/19）、全部 29 条 LAP、
   本地 Markdown 链接与 `git diff --check` 均通过。

## 来源

- 次限时间键、逆向与推进率沿用
  [ADR-0033](0033-western-secondary-progression.md) 与
  [ADR-0044](0044-western-converse-progression.md)；
- 三限 T I 时间键、逆向与月长约定沿用
  [ADR-0175](0175-western-tertiary-progression-time-key.md)；
- 推进时刻的 UT1/TT 反算与星盘重算沿用本仓库现有
  `tt_jd_from_tdb`、`ut1_jd_from_tdb` 与 `build_chart` 口径；
- 本仓库只复用自身领域实现，不复制第三方代码、数据表、字符串或资源。
