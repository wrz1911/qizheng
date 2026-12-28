# ADR-0513：应用命名动态 ayanamsa 启动选项与只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternNamedDynamicSiderealChartViewModel` 与
  `make_western_named_dynamic_sidereal_chart_view_model(provider, chart,
  ayanamsa)`，`WesternViewModel` 追加可选
  `named_dynamic_sidereal_chart`；`app/src/main.cpp` 新增启动参数
  `--dynamic-ayanamsa NAME`（`Options::dynamic_ayanamsa`），在本命视图初始
  与每次重建后构建视图（失败打印 `命名动态 ayanamsa 视图失败` 并留空），
  并新增只读 LAP 状态 `state.named_dynamic_sidereal_chart` 与
  `state.named_dynamic_sidereal_chart_list`；`app/tests/app_test.cpp` 增加
  测试；不改 `Chart`、既有 Spica/通用星定义/system-kind/锚点视图与状态、
  页面、盘种、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0512](0512-western-named-dynamic-ayanamsa-entry.md) 的
  `NamedDynamicAyanamsa`/`named_dynamic_sidereal_chart`，以及
  [ADR-0449](0449-app-star-defined-sidereal-view.md)、
  [ADR-0450](0450-app-star-defined-ayanamsa-option-lap-state.md) 的只读
  参数化视图/启动选项/LAP 状态模式

## 背景

ADR-0512 已在星历层提供 12 个命名动态 ayanamsa 的统一枚举与整盘换算，
但应用层只有静态 `AyanamsaSystem`、Spica 视图、通用星定义
（`--star-defined-ayanamsa`）与自定义锚点（`--ayanamsa-anchor`）。动态
12 个体系中的银心、银道面、真 Revati/Pushya/Sheoran 等无法通过应用查看
或验证。本轮按既有只读视图模式接入，新增启动选项与 LAP 状态，不改变
页面、盘种或视觉。

## 决定

1. 新增 `WesternNamedDynamicSiderealChartViewModel`（`ayanamsa`、
   `ayanamsa_deg`、`ayanamsa_speed_deg_per_day`、`summary`、`entries`、
   `entries_text`）与
   `make_western_named_dynamic_sidereal_chart_view_model(provider, chart,
   ayanamsa)`：调用 `named_dynamic_sidereal_chart`，`summary` 形如
   `恒星黄道 · True Citra 定义 · 黄经偏移 N.NNN° · 12 锚点`，`entries` 按
   `ChartPoint` 顺序为 12 条 `锚点 本命 X° 恒星 Y°`，失败返回带
   `named dynamic sidereal chart view` 上下文的错误；只读、不修改 `Chart`。
2. `app/src/main.cpp` 新增 `--dynamic-ayanamsa NAME`（默认关闭），接受
   `true-citra`、`true-revati`、`true-pushya`、`true-mula`、`true-sheoran`、
   `gc-0-sag`、`gc-0-cap`、`gil-brand`、`dhruva`、`gal-equ-iau1958`、
   `gal-equ`、`gal-equ-mula` 及下划线/名称写法（`citra`、`revati`、
   `pushya`、`mula`、`sheoran`、`vedic`、`ardra` 等简写）；非法名称退出
   码 2。主程序在本命视图初始与每次重建后构建并写入
   `WesternViewModel::named_dynamic_sidereal_chart`。
3. LAP 新增只读 `state.named_dynamic_sidereal_chart`（摘要）与
   `state.named_dynamic_sidereal_chart_list`（12 条 ` · ` 连接文本）；
   默认关闭时为空；不改变既有状态、页面、盘种或视觉。
4. 不改领域算法、`Chart`、既有 Spica/通用星定义/system-kind/锚点视图；
   星定义视图与静态体系视图保持原样。

## 验证

- `app/tests/app_test.cpp`：对 12 个 `NamedDynamicAyanamsa` 逐一核对
  `make_western_named_dynamic_sidereal_chart_view_model` 与领域
  `named_dynamic_sidereal_chart` 的 `ayanamsa`、`ayanamsa_deg`、速度、
  12 条 `entries`、`entries_text` 与 `恒星黄道 · <名称> 定义 · 黄经偏移
  N.NNN° · 12 锚点` 摘要；True Citra 与 Spica 视图的 entries/ayanamsa
  一致；非法枚举与 NaN TDB 返回错误；`qizheng.app` 8.48 秒通过。
- 真实 LAP：`--dynamic-ayanamsa true-citra` 启动 8.76 秒，摘要 `恒星黄道 ·
  True Citra 定义 · 黄经偏移 24.199° · 12 锚点`（首条 `太阳 本命 238.922°
  恒星 214.723°`）；`gil-brand` 启动 8.50 秒，摘要 `恒星黄道 · Galactic
  Center (Gil Brand) 定义 · 黄经偏移 22.832° · 12 锚点`（首条 216.090°）；
  `gal-equ-mula` 启动 8.89 秒，摘要 `恒星黄道 · Galactic Equator mid-Mula
  定义 · 黄经偏移 23.774° · 12 锚点`（首条 215.148°）；三例均 12 条锚点
  完整。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过；LAP 冒烟通过。
