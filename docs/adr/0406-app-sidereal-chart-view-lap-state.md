# ADR-0406：应用恒星黄道（ayanamsa）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternSiderealChartViewModel`（`system`、`kind`、`ayanamsa_deg`、
  `ayanamsa_speed_deg_per_day`、`summary`、`entries`、`entries_text`）与
  `make_western_sidereal_chart_view_model(chart, system = FaganBradley,
  kind = True)` 声明；`WesternViewModel` 追加可选 `sidereal_chart`；
  `app/src/western_view_model.cpp` 调用
  `western::sidereal_chart(chart, system, kind)`（含
  `qizheng/ayanamsa.hpp`），记录 ayanamsa 与速度并为 12 个 `ChartPoint`
  锚点生成本命/恒星黄经文本；`app/src/main.cpp` 新增启动参数
  `--ayanamsa-system`（`fagan-bradley` 默认、`lahiri`）与
  `--ayanamsa-kind`（`true` 默认、`mean`），在本命视图初始构建与每次
  重建后填充，并新增只读 LAP 状态 `state.sidereal_chart`、
  `state.sidereal_chart_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的 ayanamsa 基础、
  [ADR-0231](0231-western-sidereal-chart.md) 的
  `western::sidereal_chart(chart, system, kind)` 与
  [ADR-0232](0232-western-chart-options-sidereal-mode.md) 的
  `ChartOptions::sidereal`/`build_chart` 恒星模式，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md)“恒星黄道”段的现状
  （领域 API 已有，盘种选择器、应用界面或 LAP 未接入）

## 背景

恒星黄道 ayanamsa 与 `sidereal_chart` 领域 API 已由 ADR-0216、
ADR-0231 与 ADR-0232 提供，但应用没有对应语义视图与只读 LAP 状态；
缺口清单“恒星黄道”段仍记为未接入应用界面或 LAP。本轮沿用龙首盘/泛音盘
等专用语义视图做法，新增恒星黄道视图与启动参数，不改变主盘（仍为热带）
或界面视觉；盘种选择器与页面仍未接入。

## 决定

- 新增 `WesternSiderealChartViewModel`：
  - `system`（Fagan/Bradley 或 Lahiri）、`kind`（平或真）、
    `ayanamsa_deg`、`ayanamsa_speed_deg_per_day`；
  - `summary` 如 `恒星黄道 · Fagan/Bradley · 真 · 黄经偏移 25.103° ·
    12 锚点`；
  - `entries` 按 `ChartPoint` 枚举序（十曜、上升、中天）保存每条
    `太阳 本命 238.922° 恒星 213.819°`（本命热带黄经与恒星黄经三位
    小数）；`entries_text` 以 ` · ` 连接。
- 新增 `make_western_sidereal_chart_view_model(chart, system =
  FaganBradley, kind = True)`，调用
  `western::sidereal_chart(chart, system, kind)`；失败返回带
  `sidereal chart view: ` 前缀的错误；不调用星历、不修改 `Chart`、
  既有视图、盘种或页面。`True` 为默认，因为应用输入为热带真位置；
  调用方可显式用 `Mean` 或 `Lahiri`。
- `WesternViewModel` 追加
  `std::optional<WesternSiderealChartViewModel> sidereal_chart`；
  `app/src/main.cpp` 新增 `Options::ayanamsa_system`/`ayanamsa_kind` 与
  `--ayanamsa-system`/`--ayanamsa-kind` 启动参数（默认 Fagan/Bradley 与
  真），初始构建与每次输入重建时调用视图函数填充；LAP 新增只读
  `state.sidereal_chart`（摘要）与 `state.sidereal_chart_list`（12 条
  黄经文本）。不改变页面、盘种、布局、绘制或截图；主盘仍按
  `ChartOptions::sidereal.enabled = false` 输出热带盘；不含盘种选择器、
  应用界面输入、`ChartOptions::sidereal` 应用切换、其他 ayanamsa 体系、
  动态 ayanamsa 或页面。

## 验证

- `app/tests/app_test.cpp` 以测试本命盘独立调用
  `western::sidereal_chart(chart, FaganBradley, True)`，核对视图的
  `system`/`kind`、`ayanamsa_deg`、`ayanamsa_speed_deg_per_day`、
  `summary`（`恒星黄道 · Fagan/Bradley · 真 · 黄经偏移 N.NNN° · 12 锚点`）、
  12 条 `entries` 与 `entries_text`（按 `chart_point_name` 与三位小数
  独立拼装）；另以 `Lahiri` + `Mean` 核对摘要与 12 条文本；非法体系枚举
  与已标记恒星盘（`request.options.sidereal.enabled = true`）返回错误；
  `ctest -R 'qizheng.app$'` 通过约 8.30 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-21 00:00:00）：默认启动
  `state.sidereal_chart` 为 `恒星黄道 · Fagan/Bradley · 真 · 黄经偏移
  25.103° · 12 锚点`，`state.sidereal_chart_list` 12 条、首条 `太阳
  本命 238.922° 恒星 213.819°`，启动到读取约 7.93 秒；以
  `--ayanamsa-system lahiri --ayanamsa-kind mean` 启动读取到 `恒星黄道 ·
  Lahiri · 平 · 黄经偏移 24.219° · 12 锚点`、首条 `太阳 本命 238.922°
  恒星 214.703°`，启动到读取约 8.14 秒。
- 页面、盘种、视觉与截图不变；主盘仍为热带盘，LAP 新增状态只读。

## 来源与边界

- ayanamsa 体系/平真、`sidereal_chart` 的黄经转换与输入前提沿用
  [ADR-0216](0216-ayanamsa-sidereal-zodiac.md)、
  [ADR-0231](0231-western-sidereal-chart.md) 与
  [ADR-0232](0232-western-chart-options-sidereal-mode.md)；
- 应用专用语义视图与启动参数做法沿用
  [ADR-0388](0388-app-draconic-chart-view-lap-state.md)、
  [ADR-0389](0389-app-harmonic-chart-view-lap-state.md) 与
  [ADR-0402](0402-app-relocation-chart-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
