# ADR-0400：应用戴维森时空盘视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `std::vector<WesternRow> davison_rows` 字段与
  `make_western_davison_view_model(provider, base_request, partner_request,
  options = {})` 声明；`app/src/western_view_model.cpp` 取双方请求的显式
  `jd_ut1` 与地点构造 `DavisonBirth`，调用 `build_davison_chart`，再以
  戴维森盘自身 `request` 复用 `make_western_view_model` 的盘面字段；
  `app/src/shell.hpp` 的 `ShellViews` 追加 `western_davison` 指针；
  `app/src/main.cpp` 在初始、输入重建、第二盘面板提交与清除 JD 覆盖等
  路径以 `make_western_davison_view_model` 重建视图，并新增只读 LAP 状态
  `state.davison`；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0177](0177-western-davison-chart.md) 的戴维森时空盘领域 API
  （`build_davison_chart(provider, first, second, options)`：双方取显式
  UT1 时间中点，由离线 ΔT 年表反算 TT/TDB；空间取纬度算术平均与经度
  较短弧平均（恰 180° 取归一化算术平均）；按
  `DavisonOptions::chart_options` 调用 `build_chart` 重建真实中点星盘；
  仅用双方 UT1 与地点，不读取各自 TDB/TT 或 `ChartOptions`；非法 UT1/
  地点、时间反算失败、provider 失败或极区宫制排盘失败返回错误；不修改
  `Chart`、组合盘、关系盘、盘种、界面或 LAP）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 10 域“组合盘/时空盘/
  马盘”的现状

## 背景

戴维森时空盘领域 API 已由 ADR-0177 提供（马盘由 ADR-0181 另行提供），
应用已有组合盘与关系盘视图和第二盘覆盖输入（partner 面板与启动参数），
但戴维森盘仍无应用语义视图或 LAP。本轮沿用组合盘视图做法，接入戴维森
时空盘视图及只读 LAP 信息 `state.davison`，不改变界面视觉、不增加盘种或
页面；马盘与戴维森的推运/返照变体留待后续里程碑。

## 决定

- `WesternViewModel` 追加 `std::vector<WesternRow> davison_rows`（进入
  其他盘种时为空）；新增
  `make_western_davison_view_model(provider, base_request, partner_request,
  options = {})`，位于 `app/src/western_view_model.cpp`，并在
  `app/src/western_view_model.hpp` 声明；`app/src/shell.hpp` 的
  `ShellViews` 追加 `const WesternViewModel* western_davison = nullptr`。
- 视图取双方请求的显式 `jd_ut1` 与 `location` 构造 `DavisonBirth` 调用
  `build_davison_chart`，错误加 `davison: ` 前缀；成功时以戴维森盘自身
  `request` 调用 `make_western_view_model` 复用本命盘视图的十曜、宫头、
  相位、四角等字段，错误加 `davison view: ` 前缀；不调用其他领域路径、
  不修改 `Chart`、既有组合盘或关系盘。
- 视图 `title` 为 `戴维森盘`，`subtitle` 为 `戴维森时空盘 · <宫制>`；
  `location_subtitle` 列出两盘地点（两位小数），`footer` 列出两盘 TDB/
  UT1；`davison_rows` 固定五行：`第一盘`、`第二盘`（UT1 民用时）、
  `地点一`、`地点二`（`北纬/南纬 N.NNNN° · 东经/西经 N.NNNN°`）与
  `说明 UT1 时间中点 · 经纬度中点`。
- `app/src/main.cpp` 新增 `build_davison_view` lambda，并在初始构建、
  输入重建、第二盘面板提交与清除 JD 覆盖等路径重建
  `western_davison_view` 并更新 `shell_views.western_davison`；第二盘的
  覆盖值来自既有 `partner_request`（未覆盖时与第一盘相同，戴维森盘与
  本命盘重合）。LAP 新增只读 `state.davison`，文本由五行 `davison_rows`
  以 ` · ` 连接；不改变页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 构造带 10 天与 10°/20° 差异的
  第二盘请求，独立调用 `build_davison_chart` 并核对
  `make_western_davison_view_model` 的标题/副标题、五行信息（两盘 UT1、
  两盘地点与说明）、`chart.request` 的 TDB/UT1/地点与戴维森盘一致、
  太阳黄经与戴维森盘一致；第二盘 UT1 为 NaN 返回错误；
  `ctest -R 'qizheng.app$'` 通过约 8.16 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-21 00:00:00，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：初始 `state.davison` 为 `第一盘 UT1
  2025-11-21 00:00:00 · 第二盘 UT1 2025-11-21 00:00:00 · 地点一 北纬
  0.0000° · 东经 0.0000° · 地点二 北纬 0.0000° · 东经 0.0000° · 说明
  UT1 时间中点 · 经纬度中点`；通过第二盘面板把第二盘改为 UTC
  2025-12-01 12:00:00、北纬 10°、东经 20° 并应用后，`state.davison`
  更新为 `第一盘 UT1 2025-11-21 00:00:00 · 第二盘 UT1 2025-12-01
  12:00:00 · 地点一 北纬 0.0000° · 东经 0.0000° · 地点二 北纬
  10.0000° · 东经 20.0000° · 说明 UT1 时间中点 · 经纬度中点`；启动到
  读取约 7.92 秒。
- 页面、盘种、视觉与截图不变；本视图不含马盘、戴维森推运/返照变体、
  页面或盘种。

## 来源与边界

- 戴维森时空盘的时间 UT1 中点、空间纬度/经度中点、真实星盘重建与输入
  前提沿用 [ADR-0177](0177-western-davison-chart.md)；
- 应用视图与 LAP 信息做法沿用组合盘/关系盘视图与
  [ADR-0160](0160-western-chart-midpoints.md) 的中点点相关约定；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
