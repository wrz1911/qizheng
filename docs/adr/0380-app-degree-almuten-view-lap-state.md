# ADR-0380：应用任意度数（以本命上升接入）与中天宫神星视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDegreeAlmutenViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDegreeAlmutenViewModel> degree_almutens`；新增
  `make_western_degree_almuten_view_model(chart, options)`（默认
  `DignityOptions{}`：多罗修斯三分、埃及界、不把参与主星计入三分）；
  `app/src/western_view_model.cpp` 以本命上升黄经调用
  `almuten_of_degree` 与 `midheaven_almuten`，经 `sign_degree_text`、
  `classical_ruler_name` 生成上升、中天两点的星座/度数与并列宫神星文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.degree_almutens` 与
  `state.degree_almutens_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0226](0226-western-degree-and-house-almutens.md) 的任意度数
  与中天宫神星领域 API（`almuten_of_degree(chart, longitude_deg,
  options)` 只按该黄经的必然尊贵权重求七古典行星分数与并列最高者、昼夜
  沿用太阳几何高度判定；`midheaven_almuten(chart, options)` 使用
  `Chart::angles.midheaven_deg`；二者不调用星历、不修改 `Chart`）、
  [ADR-0354](0354-app-house-almuten-view-lap-state.md) 已接入的十二宫
  宫头宫神星视图，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 任意
  度数、中天驻留应用的现状

## 背景

ADR-0226 的宫神星领域 API 已有十二宫宫头部分由 ADR-0354 接入应用，
但任意度数（`almuten_of_degree`）与中天（`midheaven_almuten`）仍无
应用视图或 LAP。本轮沿用既有语义接入做法，只做该视图及只读 LAP 状态，
不改变界面视觉；不预置界面角度输入，任意度数 API 以本命上升黄经接入作为
实际用例，中天调用专用 API。

## 决定

- 新增 `WesternDegreeAlmutenViewModel`，含 `day_chart`、`summary`、
  `entries`、`entries_text`，并作为可选字段 `degree_almutens` 追加到
  `WesternViewModel`，不改动既有字段与主盘显示。
- 新增 `make_western_degree_almuten_view_model(chart, options)`：以本命
  上升黄经调用 `almuten_of_degree`、以 `midheaven_almuten` 求中天；
  条目按上升、中天顺序，格式如 `上升 狮子 28°04′ 太阳`（点名称、星座/
  度数与并列宫神星中文名用 `、` 连接；度分格式同既有宫头宫神星视图）；
  `summary` 如 `宫神星 2 点 · 夜盘`；`entries_text` 以 ` · ` 连接。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.degree_almutens`（摘要）与
  `state.degree_almutens_list`（条目连接文本）。
- 本视图不加入宫位/日主/时主加权、宫神星加重或偶然尊贵，不改动锚点、
  宫头、相位计算或既有视图，不新增领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `almuten_of_degree(chart,
  chart.angles.ascendant_deg)` 与 `midheaven_almuten(chart)`，按星座/度分
  与 `classical_ruler_name` 逐条拼期望，核对 `entries`、`entries_text`、
  `summary` 与 `day_chart`；并把太阳黄经设为 NaN 核对错误路径。专项
  `ctest -R 'qizheng.app$'` 通过约 8.21 秒。
- 真实 LAP：启动到读取状态约 7.89 秒，`state.degree_almutens` 为
  `宫神星 2 点 · 夜盘`，`state.degree_almutens_list` 为 2 条（`上升 狮子
  28°04′ 太阳 · 中天 双子 2°19′ 水星`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命上升与中天的宫神星语义文本；每次本命视图重建
  计算一次（只用既有必然尊贵权重与太阳几何高度，不调用星历），不进入
  每帧绘制；真实星历下启动到读取完成约 7.89 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫头宫神星（见既有
  `house_almutens`）、宫位/日主/时主加权、宫神星加重或页面。

## 来源与边界

- 任意度数/中天宫神星的必然尊贵权重、昼夜判定、并列宫神星与输入前提
  沿用 [ADR-0226](0226-western-degree-and-house-almutens.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0354](0354-app-house-almuten-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
