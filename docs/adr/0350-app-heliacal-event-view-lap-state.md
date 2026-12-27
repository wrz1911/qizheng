# ADR-0350：应用固定恒星偕日升/偕日没视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternHeliacalEventViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternHeliacalEventViewModel> heliacal_events`；新增
  `make_western_heliacal_event_view_model(provider, start_jd_tdb,
  end_jd_tdb, location, options)`（默认 `HeliacalOptions{}`）；
  `app/src/western_view_model.cpp` 对 60 颗 BSC5 子集恒星调用
  `heliacal_events` 并经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 生成 UT1
  文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后以本命时刻
  前后各 15 天（30 天窗口）与本命地点填充该字段，并新增只读 LAP 状态
  `state.heliacal_events` 与 `state.heliacal_events_list`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0283](0283-western-fixed-star-heliacal-events.md) 的固定
  恒星偕日升/偕日没领域 API（`heliacal_events`，太阳几何高度默认 −6°
  与太阳地方时角正负的显式可见性判据，窗口上限 366 天，位于
  `qizheng_ephemeris`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“固定恒星偕日
  升/偕日没尚未接入应用”的现状

## 背景

固定恒星偕日升/偕日没领域 API 已由 ADR-0283 提供：以恒星升起/落下
事件为候选，用太阳几何高度阈值（默认 −6° 民用昏影）与太阳地方时角
正负区分晨/昏，在可见性转变处报告 `HeliacalRising`/`HeliacalSetting`；
窗口须正且不超过 366 天，需要地点与地球定向，位于
`qizheng_ephemeris`。应用侧已有固定恒星每日升落与中天视图（ADR-0339）
与偕日合视图（ADR-0340），但偕日升/偕日没仍无应用视图，LAP 无法
读取；缺口清单明确记为尚未接入应用。本轮沿用既有语义接入做法，只做
偕日升落视图及只读 LAP 状态，不改变界面视觉；默认 30 天窗口与本命
地点以控制每次视图重建的星历调用成本。

## 决定

1. 在应用视图模型新增 `WesternHeliacalEventViewModel`（`summary`、
   `events`、`events_text`），并在 `WesternViewModel` 中追加可选
   `heliacal_events`；新增
   `make_western_heliacal_event_view_model(provider, start_jd_tdb,
   end_jd_tdb, location, options)`。
2. 计算口径：
   - 对 60 颗 BSC5 子集恒星逐个调用
     `heliacal_events(provider, star, start_jd_tdb, end_jd_tdb, location,
     options)`（默认 `HeliacalOptions{}`：太阳高度阈值 -6°、恒星高度
     沿用 `RiseSetOptions` 默认 -0.5667°）；
   - 事件时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时
     文本，每条为 `恒星英文名 偕日升/偕日没 UT1 时刻 太阳高度 …° 时角
     …°`（太阳高度与时角三位小数，时角保留负号表示上午侧）；
   - `summary` 为 `地点 纬度 …° 经度 …° · 窗口 起点–终点 UT1 · 60 颗
     固定恒星 · N 条偕日升落事件`；`events_text` 以 ` · ` 连接；
   - 任一恒星计算或时间换算失败时返回带 `heliacal event view` 上下文的
     错误，不静默跳过；窗口非法、地点无效（纬度须在 (-90, 90)、经度
     有限）由领域 API 报错。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后，以本命时刻前后
   各 15 天（30 天窗口）与本命地点调用上述函数并填充
   `WesternViewModel::heliacal_events`；新增只读 LAP 状态
   `state.heliacal_events` 与 `state.heliacal_events_list`；不改页面、
   盘种、布局、绘制或截图。
4. 真实 LAP 读取（本命 UT1 2025-11-20 23:58:51，地点 0°/0°）：
   `state.heliacal_events` 为
   `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 4 条偕日升落事件`；
   `state.heliacal_events_list` 为 4 条（首条 `Antares 偕日没
   2025-11-25 18:13:45 UT1 太阳高度 -6.212° 时角 96.652°`，另有
   `Kochab 偕日升`、`Zubeneschamali 偕日没/偕日升`）；启动到读取
   完成约 7.16 秒。
5. 验证：`app/tests/app_test.cpp` 以桩 provider 独立调用
   `heliacal_events` 核对每条事件文本（名称、事件名、UT1 时刻、太阳
   高度与时角）、`summary` 与 `events_text`；空窗口（`start == end`）
   与地点纬度 90° 返回错误；三套构建零告警，CTest 19/19、20/20、20/20，
   文档相对链接扫描 0 缺失，`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命前后 15 天、本命地点下 60 颗固定恒星的偕日升
  与偕日没事件（名称、UT1 时刻、太阳高度与时角）；每次本命视图重建
  计算一次（需要星历与地球定向），不进入每帧绘制；真实星历下启动到
  读取完成约 7.16 秒（较纯视位置视图慢，因需对 60 颗恒星做每日升落
  搜索与可见性判定）。
- 页面、盘种、视觉与截图不变；恒星环未接入；本视图不含偕日合（已由
  ADR-0340 单独视图）、其他恒星、时区/民用日划分、arcus visionis
  文明判据或页面。

## 来源与边界

- 偕日升/偕日没的可见性判据、阈值、窗口上限与事件语义沿用
  [ADR-0283](0283-western-fixed-star-heliacal-events.md) 与
  [ADR-0192](0192-western-fixed-stars.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0340](0340-app-heliacal-conjunction-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
