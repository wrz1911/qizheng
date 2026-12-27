# ADR-0405：应用真太阳时/平太阳时/均时差视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternSolarTimeViewModel`（`apparent_hour_angle_deg`、
  `apparent_hours`、`mean_hours`、`equation_hours`、
  `equation_degrees`、`equation_minutes`、`summary`、`rows`、
  `rows_text`）与 `make_western_solar_time_view_model(chart)` 声明；
  `WesternViewModel` 追加可选 `solar_time`；`app/src/western_view_model.cpp`
  依次调用 `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
  `equation_of_time(chart)` 生成数值、摘要与三行文本；`app/src/main.cpp`
  在本命视图初始构建与每次重建后填充，并新增只读 LAP 状态
  `state.solar_time`、`state.solar_time_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0273](0273-western-apparent-solar-time.md) 的真太阳时
  （`apparent_solar_time(chart)`：视太阳地方时角与 `(12 + H/15) mod 24`
  小时）、[ADR-0274](0274-western-mean-solar-time-equation-of-time.md) 的
  平太阳时（`mean_solar_time(chart)`：UT1 当日时刻 + 东经/15° 模 24 小时）
  与均时差（`equation_of_time(chart)`：真 − 平，差值按 24 小时取主值并
  归一到 (−12,12]，`hours`/`degrees`/`minutes`）领域 API，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “输入与观测”段的现状
  （领域 API 未接入界面）

## 背景

真太阳时、平太阳时与均时差的领域 API 已由 ADR-0273、ADR-0274 提供，但
应用没有对应语义视图与只读 LAP 状态；缺口清单“输入与观测”段把它们记为
领域 API、未接入界面。本轮沿用只读语义接入做法，新增太阳时视图与 LAP
状态，不改变输入面板、盘种或界面视觉；时区/夏令时/城市库仍属未实现。

## 决定

- 新增 `WesternSolarTimeViewModel`：
  - 数值字段：`apparent_hour_angle_deg`（[0,360)）、`apparent_hours`
    （[0,24)）、`mean_hours`（[0,24)）、`equation_hours`、
    `equation_degrees`、`equation_minutes`；
  - `summary` 如 `真太阳时 0.237 时 · 平太阳时 0.000 时 · 均时差 0.237 时`；
  - `rows` 固定三行：`真太阳时`（`时角 N.NNN° · N.NNN 时`）、`平太阳时`
    （`N.NNN 时`）与 `均时差`（`N.NNN 时 · N.NNN° · N.NNN 分`）；
  - `rows_text` 为 `标签 值` 以 ` · ` 连接。
- 新增 `make_western_solar_time_view_model(chart)`，顺序调用
  `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
  `equation_of_time(chart)`，任一失败返回带 `solar time view: ` 前缀的
  错误；不调用星历、不修改 `Chart`、不改变既有视图字段、界面或盘种；
  恒星黄道盘或非法太阳/GAST/交角/经度时传播领域错误；不含时区、夏令时、
  民用日期、城市库或页面。
- `WesternViewModel` 追加
  `std::optional<WesternSolarTimeViewModel> solar_time`；`app/src/main.cpp`
  在本命视图初始构建与每次输入重建后调用视图函数填充。LAP 新增只读
  `state.solar_time`（摘要）与 `state.solar_time_list`（三行文本）。
  不改变页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以测试本命盘（北京 39.9042°/116.4074°）独立
  调用 `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
  `equation_of_time(chart)`，核对视图六个数值字段、`summary`、三行
  `rows` 的标签与值及 `rows_text`（均按三位小数独立拼装）；把
  `chart.orientation.gast_deg` 置 NaN 后返回错误；
  `ctest -R 'qizheng.app$'` 通过约 8.17 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-21 00:00:00、地点 0°/0°）：初始
  `state.solar_time` 为 `真太阳时 0.237 时 · 平太阳时 0.000 时 · 均时差
  0.237 时`，`state.solar_time_list` 为 `真太阳时 时角 183.552° · 0.237
  时 · 平太阳时 0.000 时 · 均时差 0.237 时 · 3.552° · 14.207 分`；通过
  “时间/地点”面板把星盘时刻改为 UTC 2025-12-01 12:00:00 后，
  `state.solar_time` 更新为 `真太阳时 12.181 时 · 平太阳时 12.000 时 ·
  均时差 0.181 时`，`state.solar_time_list` 更新为 `真太阳时 时角
  2.722° · 12.181 时 · 平太阳时 12.000 时 · 均时差 0.181 时 · 2.721° ·
  10.886 分`；启动到读取约 8.12 秒。
- 页面、盘种、视觉与截图不变；输入面板不使用真太阳时，时区/夏令时/
  城市库仍未接入。

## 来源与边界

- 真太阳时、平太阳时与均时差的公式、输入前提与错误边界沿用
  [ADR-0273](0273-western-apparent-solar-time.md) 与
  [ADR-0274](0274-western-mean-solar-time-equation-of-time.md)；
- 应用只读语义视图与 LAP 状态做法沿用
  [ADR-0403](0403-app-phased-aspects-view-lap-state.md) 与
  [ADR-0404](0404-app-fixed-star-declination-latitude-views-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
