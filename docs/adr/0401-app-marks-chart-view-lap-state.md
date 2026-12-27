# ADR-0401：应用马盘视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternMarksViewModel`（`first`、`second`、`rows`、`footer`）与
  `make_western_marks_view_model(provider, base_request, partner_request,
  options = {})` 声明；`app/src/western_view_model.cpp` 分别建两张本命盘，
  以双方显式 `jd_ut1` 与地点调用 `build_davison_chart` 得戴维森关系盘，
  再对每一方调用 `build_marks_chart(provider, 本命盘, 关系盘, options)`，
  并以马盘自身 `request` 复用 `make_western_view_model` 的盘面字段；
  `app/src/shell.hpp` 的 `ShellViews` 追加 `western_marks` 指针；
  `app/src/main.cpp` 在初始、输入重建、第二盘面板提交与清除 JD 覆盖等
  路径重建视图，并新增只读 LAP 状态 `state.marks`；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0181](0181-western-marks-chart.md) 的马盘领域 API
  （`build_marks_chart(provider, natal, relationship, options)`：取一方本命
  盘与戴维森关系盘的请求 UT1/地点再做一次戴维森中点，按
  `options.chart_options` 重建真实星盘，两方各调用一次得到各自马盘；
  不修改 `Chart`、关系盘、组合盘、盘种、界面或 LAP）、
  [ADR-0177](0177-western-davison-chart.md) 的戴维森盘与
  [ADR-0400](0400-app-davison-chart-view-lap-state.md) 的应用戴维森视图做法，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 10 域“组合盘/时空盘/
  马盘”的现状

## 背景

马盘（Marks chart）领域 API 已由 ADR-0181 提供：先以双方出生数据建立
戴维森关系盘，再分别取一方本命盘与该关系盘做第二张戴维森盘，一段关系
得到两张马盘。应用已有组合盘、关系盘与戴维森视图和第二盘覆盖输入
（partner 面板与启动参数），但马盘仍无应用语义视图或 LAP。本轮沿用
戴维森视图做法，接入两方马盘视图及只读 LAP 信息 `state.marks`，不改变
界面视觉、不增加盘种或页面；戴维森/关系/组合的推运变体留待后续里程碑。

## 决定

- 新增 `WesternMarksViewModel`（`WesternViewModel first`、`second`、
  `std::vector<WesternRow> rows`、`std::string footer`），位于
  `app/src/western_view_model.hpp`；新增
  `make_western_marks_view_model(provider, base_request, partner_request,
  options = {})`，位于 `app/src/western_view_model.cpp` 并在头文件声明；
  `app/src/shell.hpp` 的 `ShellViews` 追加
  `const WesternMarksViewModel* western_marks = nullptr`。
- 视图函数先以 `make_western_view_model` 分别建两张本命盘（错误前缀
  `marks base: `/`marks partner: `），再以双方显式 `jd_ut1` 与 `location`
  调用 `build_davison_chart` 得戴维森关系盘（错误前缀
  `marks relationship: `）；随后对第一方以第一张本命盘、对第二方以第二张
  本命盘分别调用 `build_marks_chart`（错误前缀 `marks first: `/
  `marks second: `），并以两张马盘自身 `request` 复用
  `make_western_view_model` 的十曜、宫头、相位、四角等字段（错误前缀
  `marks first view: `/`marks second view: `）；不修改 `Chart`、既有
  组合盘/关系盘/戴维森盘或页面。
- `first.title` 为 `第一方马盘`、`second.title` 为 `第二方马盘`，两者
  `subtitle` 均为 `马盘 · <宫制>`；`footer` 为
  `马盘 · 本命与戴维森关系盘二次中点`。`rows` 固定六行：`第一方马盘`
  （`UT1 <民用时> · <马盘地点>`）、`第二方马盘`（同上）、`关系盘`
  （`UT1 <民用时>`）、`地点一`、`地点二`（双方本命地点，格式
  `北纬/南纬 N.NNNN° · 东经/西经 N.NNNN°`）与
  `说明 本命与戴维森关系盘二次中点`。
- `app/src/main.cpp` 新增 `build_marks_view` lambda，在初始构建、输入
  重建、第二盘面板提交与清除 JD 覆盖等路径重建 `western_marks_view` 并
  更新 `shell_views.western_marks`；第二盘的覆盖值来自既有
  `partner_request`（未覆盖时与第一盘相同，两张马盘与本命盘重合）。LAP
  新增只读 `state.marks`，文本由六行 `rows` 以 ` · ` 连接；不改变页面、
  盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 构造带 10 天与 10°/20° 差异的
  第二盘请求，独立调用 `build_chart`（两张本命盘）、`build_davison_chart`
  （关系盘）与 `build_marks_chart`（两张马盘），核对
  `make_western_marks_view_model` 的标题/副标题、六行信息（两方马盘
  UT1 与马盘地点、关系盘 UT1、双方本命地点与说明）、两方 `chart.request`
  的 TDB/UT1 与对应马盘一致、太阳黄经与对应马盘一致、两方 UT1 等于
  `0.5 × 本命 UT1 + 0.5 × 关系盘 UT1`（误差 <1e-9）；第二盘 UT1 为
  NaN 返回错误；`ctest -R 'qizheng.app$'` 通过约 8.24 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-21 00:00:00，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：初始 `state.marks` 为 `第一方马盘 UT1
  2025-11-21 00:00:00 · 北纬 0.0000° · 东经 0.0000° · 第二方马盘 UT1
  2025-11-21 00:00:00 · 北纬 0.0000° · 东经 0.0000° · 关系盘 UT1
  2025-11-21 00:00:00 · 地点一 北纬 0.0000° · 东经 0.0000° · 地点二
  北纬 0.0000° · 东经 0.0000° · 说明 本命与戴维森关系盘二次中点`；
  通过第二盘面板把第二盘改为 UTC 2025-12-01 12:00:00、北纬 10°、东经
  20° 并应用后，`state.marks` 更新为 `第一方马盘 UT1 2025-11-23
  15:00:00 · 北纬 2.5000° · 东经 5.0000° · 第二方马盘 UT1 2025-11-28
  21:00:00 · 北纬 7.5000° · 东经 15.0000° · 关系盘 UT1 2025-11-26
  06:00:00 · 地点一 北纬 0.0000° · 东经 0.0000° · 地点二 北纬 10.0000°
  · 东经 20.0000° · 说明 本命与戴维森关系盘二次中点`；启动到读取约
  8.02 秒。
- 页面、盘种、视觉与截图不变；本视图不含马盘页面、马盘推运/返照变体、
  关系盘或马盘的其他变体。

## 来源与边界

- 马盘“本命盘 + 戴维森关系盘第二次中点”的定义、时间/空间中点与输入
  契约沿用 [ADR-0181](0181-western-marks-chart.md)；
- 应用视图与 LAP 信息做法沿用 [ADR-0400](0400-app-davison-chart-view-lap-state.md)
  与 [ADR-0160](0160-western-chart-midpoints.md) 的中点点相关约定；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
