# ADR-0340：应用固定恒星偕日合视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternHeliacalConjunctionViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternHeliacalConjunctionViewModel>
  heliacal_conjunctions`；新增 `make_western_heliacal_conjunction_view_model(
  provider, start_jd_tdb, end_jd_tdb)`；`app/src/western_view_model.cpp`
  对 60 颗 BSC5 子集恒星调用 `heliacal_conjunctions` 并经
  `ut1_jd_from_tdb`/`civil_from_ut1_jd` 生成 UT1 文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后以本命时刻前后各
  15 天（30 天窗口）填充该字段，并新增只读 LAP 状态
  `state.heliacal_conjunctions` 与 `state.heliacal_conjunctions_list`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0284](0284-western-fixed-star-heliacal-conjunctions.md) 的
  偕日合领域 API（恒星与太阳视黄经相等，1 天采样与 60 次二分，位于
  `qizheng_ephemeris`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“固定恒星偕日
  升/偕日没/偕日合尚未接入应用”的现状

## 背景

偕日合领域 API 已由 ADR-0284 提供：`heliacal_conjunctions(provider,
star, start_jd_tdb, end_jd_tdb)` 以 1 天采样并按 `remainder(star − sun,
360)` 的过零区间做 60 次二分，求恒星与太阳视黄经相等的时刻；窗口须正
且不超过 366 天，不需要地点、地球定向或宫头。应用侧已有固定恒星每日
升落与中天视图（ADR-0339），但偕日合仍无应用视图，LAP 无法读取；
偕日升/偕日没（ADR-0283）仍由领域 API 提供，未接入应用。本轮沿用既有
语义接入做法，只做偕日合视图及只读 LAP 状态，不改变界面视觉；默认
30 天窗口以控制每次视图重建的星历调用成本。

## 决定

1. 在应用视图模型新增 `WesternHeliacalConjunctionViewModel`，并在
   `WesternViewModel` 中追加可选 `heliacal_conjunctions` 字段；其他盘种
   或失败时为空。
2. 新增 `make_western_heliacal_conjunction_view_model(provider,
   start_jd_tdb, end_jd_tdb)`：对 60 颗 BSC5 子集恒星逐个调用
   `heliacal_conjunctions(provider, star, start_jd_tdb, end_jd_tdb)`；
   每个事件的 TDB 时刻经 `ut1_jd_from_tdb`（离线 ΔT 年表，不是 IERS
   EOP/DUT1）与 `civil_from_ut1_jd`、`format_civil_time` 转为 UT1 民用时
   文本。
3. `summary` 为 `窗口 {UT1 起}–{UT1 止} UT1 · 60 颗固定恒星 · N 次偕日合`
   的形式；`events` 按 `FixedStar` 枚举顺序与各恒星领域事件顺序保存每条
   `Antares 偕日合 2025-12-02 01:34:07 UT1 黄经 250.119°`（恒星英文
   常用名、UT1 时刻与合时黄经三位小数），`events_text` 以 ` · ` 连接。
4. 窗口非法（`start == end` 为空区间；超过 366 天由领域报错）、任一恒星
   计算或时间换算失败时返回带 `heliacal conjunction view` 上下文的错误，
   不静默跳过；不修改任何领域对象、不改既有视图字段。
5. 主程序在本命视图初始构建与每次输入重建后，以本命时刻前后各 15 天
   （30 天窗口，`chart.request.jd_tdb ± 15`）调用上述函数并写入
   `WesternViewModel::heliacal_conjunctions`；不依赖地点，不新增页面、
   时间范围选择或选项 UI。
6. LAP 新增两个只读语义状态：`state.heliacal_conjunctions`（`summary`）与
   `state.heliacal_conjunctions_list`（`events_text`）；视图不可用时为空；
   只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider、本命时刻前后各 15 天的 30 天
  窗口独立调用 60 颗恒星的 `heliacal_conjunctions`，核对 `summary`、
  逐条事件文本（恒星英文名、偕日合、UT1 时刻与黄经）与 `events_text`；
  核对 `start == end` 返回错误。
- 真实 LAP 读取 `state.heliacal_conjunctions` 得
  `窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 2 次偕日合`；
  `state.heliacal_conjunctions_list` 得 2 条：`Antares 偕日合 2025-12-02
  01:34:07 UT1 黄经 250.119°` 与 `Zubeneschamali 偕日合 2025-11-11
  21:02:59 UT1 黄经 229.728°`。真实星历下启动到读取完成约 3.43 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 30 天窗口内 60 颗固定恒星的偕日合 UT1 时刻与
  黄经；每次本命视图重建多调用六十次 30 天窗口偕日合搜索（1 天采样与
  过零二分），只在视图重建时发生，不进入每帧绘制；真实星历下启动到
  读取完成约 3.43 秒。
- 页面、盘种、视觉与截图不变；偕日升/偕日没（`heliacal_events`，需
  地点、0.01 天采样与全年窗口成本）暂未接入应用，恒星环与页面未接入；
  应用默认窗口为本命 ±15 天，其他窗口可由领域 API 或后续 UI 显式调用。

## 来源与边界

- 偕日合定义、采样/二分、排序、窗口与错误校验沿用
  [ADR-0284](0284-western-fixed-star-heliacal-conjunctions.md)；
- 时间换算沿用 qizheng 的离线 ΔT 年表与 `ut1_jd_from_tdb` /
  `civil_from_ut1_jd`，不声称是 IERS EOP/DUT1 实测；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
