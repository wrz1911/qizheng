# ADR-0389：应用泛音盘语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHarmonicChartViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternHarmonicChartViewModel> harmonic_chart`；新增
  `make_western_harmonic_chart_view_model(chart, harmonic = 5, options = {})`；
  `app/src/western_view_model.cpp` 调用
  `build_harmonic_chart(chart, harmonic, options)`，经 `chart_point_name`、
  `aspect_name` 生成 12 条锚点与相位文本；`app/src/main.cpp` 在本命视图
  初始构建与每次重建后以谐波数 5 填充该字段，并新增只读 LAP 状态
  `state.harmonic_chart`、`state.harmonic_chart_list` 与
  `state.harmonic_chart_aspects`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0194](0194-western-draconic-harmonic-charts.md) 的泛音盘
  领域 API（`build_harmonic_chart(chart, harmonic, options)`：把十曜、
  上升与中天的归一化黄经乘以整数谐波数后归一到 `[0,360)`，重算星座内
  度数，按 `HarmonicChartOptions::aspect_orbs` 在十二锚点间求相位；
  谐波数 1..360；只读取十二锚点黄经，不读宫头、黄纬、地点、相位表或
  地球定向，不调用星历、不修改 `Chart`）与 [ADR-0388](0388-app-draconic-chart-view-lap-state.md)
  的龙首盘应用视图/LAP 接入现状

## 背景

泛音盘领域 API 已由 ADR-0194 提供，与龙首盘同属第三方功能缺口第 24 域
“特殊盘型”。应用侧已有龙首盘语义视图与只读 LAP 状态（ADR-0388），
泛音盘仍无应用语义视图或 LAP。本轮沿用既有语义接入做法，只做该视图及
只读 LAP 状态，不改变界面视觉；应用以最常见的 5 次谐波（H5）作为
默认谐波数，并保留视图函数的谐波数与选项参数供测试与后续接入使用。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternHarmonicChartViewModel { summary, entries, entries_text,
  aspects, aspects_text }`，并在 `WesternViewModel` 追加可选
  `harmonic_chart`；新增
  `make_western_harmonic_chart_view_model(chart, harmonic = 5, options = {})`。
- 视图以 `harmonic`（默认 5，须为 1..360）与 `options`（默认
  `HarmonicChartOptions{}`，即 `AspectOrbs` 主要五项默认容许度）调用
  `build_harmonic_chart(chart, harmonic, options)`，错误统一加
  `harmonic chart view: ` 前缀；不调用星历、不修改 `Chart`、不改变
  界面视觉或既有视图字段。
- `entries` 按 `ChartPoint` 枚举序（十曜、上升、中天）保存 12 条
  `太阳 本命 238.922° 泛音 114.609°`（本命与谐波后黄经三位小数，
  直接读 `harmonic_chart.points[index].longitude_deg`）；`entries_text`
  以 ` · ` 连接。
- `aspects` 按领域顺序（`first < second` 的锚点对序、每对最多一条）
  保存每条 `太阳 合相 水星 分离 7.186° 容许 7.186°`（双方 `ChartPoint`
  名、相位名、分离角与容许度三位小数）；`aspects_text` 以 ` · ` 连接。
- `summary` 为 `泛音盘 H5 · 12 锚点 · 22 相位`（谐波数、锚点数与相位
  条数；谐波数取自结果 `harmonic` 字段，锚点数固定 12）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后以谐波数 5 调用视图
  填充 `WesternViewModel::harmonic_chart`；LAP 新增只读
  `state.harmonic_chart`（摘要）、`state.harmonic_chart_list`（12 条
  锚点文本）与 `state.harmonic_chart_aspects`（相位文本）；不改变页面、
  盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `build_harmonic_chart(chart, 5)` 与视图函数，按 `chart_point_name`、
  `aspect_name` 与三位小数逐条拼期望，核对 `entries`、`entries_text`、
  `aspects`、`aspects_text` 与 `summary`；谐波数 0 与上升黄经 NaN 均返回
  错误；`ctest -R 'qizheng.app$'` 通过约 8.13 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.harmonic_chart` 为 `泛音盘 H5 ·
  12 锚点 · 22 相位`，`state.harmonic_chart_list` 为 12 条（首条 `太阳
  本命 238.922° 泛音 114.609°`，末条 `中天 本命 62.328° 泛音
  311.640°`），`state.harmonic_chart_aspects` 为 22 条（首条 `太阳 合相
  水星 分离 7.186° 容许 7.186°`）；启动到读取完成约 7.90 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫头、星座、落宫、含义解释、
  其他谐波数页面或页面。

## 来源与边界

- 泛音盘的谐波变换、容许度、相位匹配、排序与输入前提沿用
  [ADR-0194](0194-western-draconic-harmonic-charts.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0388](0388-app-draconic-chart-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
