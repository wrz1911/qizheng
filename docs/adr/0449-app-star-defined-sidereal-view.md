# ADR-0449：应用通用恒星定义动态 ayanamsa 的参数化语义视图

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternStarDefinedSiderealChartViewModel` 与
  `make_western_star_defined_sidereal_chart_view_model(provider, chart,
  star, sidereal_longitude_deg)`；调用 `star_sidereal_chart`（ADR-0448），
  回显所用恒星与指定黄经并生成 12 条锚点文本与摘要；不修改 Spica 视图、
  system/kind 恒星黄道视图、主程序、LAP 状态、页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增领域算法、星历、数据文件、LAP 状态或
  页面
- 承接：[ADR-0448](0448-western-star-defined-ayanamsa.md) 的通用恒星定义
  `star_ayanamsa_deg`/`star_sidereal_chart`、[ADR-0443](0443-app-spica-sidereal-view-lap-state.md)
  的应用 Spica 视图模式，以及
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的恒星黄道语义
  视图做法

## 背景

ADR-0448 在星历层提供任意固定恒星 + 指定恒星黄经的通用动态 ayanamsa
与整盘换算（`star_ayanamsa_deg`/`star_sidereal_chart`），但应用恒星黄道
视图只有 system/kind 与固定 Spica 两种入口，调用方若要用其他星位定义
（如 `Regulus` 固定在 150°）只能直接使用领域函数、无法得到与既有视图
同格式的锚点文本。本轮把通用入口以参数化应用语义视图形式暴露，供调用方
或测试显式使用，不新增视觉。

## 决定

1. 新增 `WesternStarDefinedSiderealChartViewModel`（`star`、
   `sidereal_longitude_deg`、`ayanamsa_deg`、
   `ayanamsa_speed_deg_per_day`、`summary`、`entries`、`entries_text`）
   与 `make_western_star_defined_sidereal_chart_view_model(provider, chart,
   star, sidereal_longitude_deg)`。
2. 以 `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`
   换算整盘：按 `ChartPoint` 顺序生成 12 条
   `锚点 本命 X° 恒星 Y°` 文本；`summary` 为
   `恒星黄道 · <星名> 定义 N.NNN° · 黄经偏移 N.NNN° · 12 锚点`（如
   `恒星黄道 · Regulus 定义 150.000° · 黄经偏移 12.345° · 12 锚点`）；
   失败返回带 `star defined sidereal chart view` 上下文的错误。只读、
   不修改 `Chart`。
3. 本函数为参数化视图：无固定默认恒星/黄经，主程序不自动构建它，也不新增
   LAP 状态；调用方/测试显式选择 `star` 与 `sidereal_longitude_deg`。
   既有 Spica 视图（`state.spica_sidereal_chart`）与 system/kind 视图
   （`state.sidereal_chart`）不变。
4. 不新增领域 API、不改 `star_ayanamsa_deg`/`star_sidereal_chart` 或
   `ChartOptions`；只做应用层调用、文本格式化与结构体回显。

## 验证

- `app_test`（桩 provider）：`make_western_star_defined_sidereal_chart_view_model(
  provider, chart, FixedStar::Spica, 180.0)` 与
  `make_western_spica_sidereal_chart_view_model` 的 `ayanamsa_deg`、速度、
  `entries`/`entries_text` 一致，摘要前缀为
  `恒星黄道 · Spica 定义 180.000° · 黄经偏移 `；`Regulus` + `150°` 与
  领域 `star_sidereal_chart` 的 `ayanamsa_deg`/速度一致、12 条 `entries`、
  摘要前缀为 `恒星黄道 · Regulus 定义 150.000° · 黄经偏移 `；错误路径
  覆盖非法 `FixedStar`、NaN 指定黄经与已标记恒星黄道的 `Chart`；专项
  `qizheng.app` 通过。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 调用方可在应用层以任意固定恒星 + 指定黄经生成与既有视图同格式的语义
  视图文本；无需修改领域层或核心 `AyanamsaSystem`。
- 因没有固定默认定义，主程序不自动构建该视图，LAP 不新增状态；页面、
  盘种、布局、绘制和截图不变；图形展示留待人工配合。
- 视图需要 `qizheng_ephemeris`（provider 与固定恒星表）。

## 来源与边界

- 通用恒星定义公式、误差与整盘换算沿用
  [ADR-0448](0448-western-star-defined-ayanamsa.md)；
- 应用恒星黄道视图与测试做法沿用
  [ADR-0443](0443-app-spica-sidereal-view-lap-state.md) 与
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
