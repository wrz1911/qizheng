# ADR-0452：应用自定义 ayanamsa 锚点视图、启动选项与只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternAnchoredSiderealChartViewModel` 与
  `make_western_anchored_sidereal_chart_view_model(chart, anchor,
  kind = True)`；`WesternViewModel` 追加可选 `anchored_sidereal_chart`；
  `app/src/main.cpp` 新增启动参数 `--ayanamsa-anchor JD:DEG`（默认关闭，
  与 `--ayanamsa-kind` 配合）与 `qizheng::AyanamsaAnchor` 选项，在本命
  视图初始与每次重建后构建并写入该字段（失败打印
  `自定义锚点恒星黄道视图失败` 并留空）；新增只读 LAP
  `state.anchored_sidereal_chart` 与 `state.anchored_sidereal_chart_list`；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0451](0451-western-sidereal-anchor-chart-options.md) 的
  `SiderealOptions::anchor` 与 `sidereal_chart(chart, anchor, kind)`、
  [ADR-0430](0430-ayanamsa-custom-anchor.md) 的 `AyanamsaAnchor`、
  [ADR-0449](0449-app-star-defined-sidereal-view.md) 的应用通用恒星定义
  视图与 [ADR-0443](0443-app-spica-sidereal-view-lap-state.md) 的 LAP 状态
  模式

## 背景

ADR-0451 把用户自定义 ayanamsa 锚点接入 `SiderealOptions`/`build_chart`
并提供 `sidereal_chart(chart, anchor, kind)`，但应用恒星黄道视图只有
system/kind、固定 Spica 与通用恒星定义三种入口，启动参数与 LAP 也无法
显示自定义锚点转换。本轮按既有语义视图与启动选项模式接入自定义锚点，
默认关闭，不改变既有视图、主盘或页面。

## 决定

1. 新增 `WesternAnchoredSiderealChartViewModel`（`anchor`、`kind`、
   `ayanamsa_deg`、`ayanamsa_speed_deg_per_day`、`summary`、`entries`、
   `entries_text`）与
   `make_western_anchored_sidereal_chart_view_model(chart, anchor,
   kind = True)`：调用 `sidereal_chart(chart, anchor, kind)` 换算整盘，
   按 `ChartPoint` 顺序生成 12 条 `锚点 本命 X° 恒星 Y°` 文本；`summary`
   为 `恒星黄道 · 自定义锚点 JD N.NNN N.NNN° · 真/平 · 黄经偏移 N.NNN° ·
   12 锚点`；失败返回带 `anchored sidereal chart view` 上下文的错误；
   只读、不修改 `Chart`。
2. 新增启动参数 `--ayanamsa-anchor JD:DEG`：按 `:` 分隔参考 TT 儒略日与
   锚点平 ayanamsa 值，两项用既有 `parse_double` 解析且须有限；默认关闭；
   与 `--ayanamsa-kind` 配合（默认真）；格式非法、缺参数或非有限值返回
   用法失败。启用时主程序在本命视图初始与每次重建后调用上述视图，写入
   `WesternViewModel::anchored_sidereal_chart`；失败打印
   `自定义锚点恒星黄道视图失败` 并留空。
3. 只读 LAP 新增 `state.anchored_sidereal_chart`（摘要）与
   `state.anchored_sidereal_chart_list`（12 条，以 ` · ` 连接）；默认关闭
   时为空。既有 `state.spica_sidereal_chart`、`state.sidereal_chart`、
   `state.star_defined_sidereal_chart` 与页面、盘种、布局、绘制和截图
   不变；本选项只作用于只读语义视图，不改 `build_chart` 的主盘选项。
4. 不新增领域 API、不改 `SiderealOptions`/`build_chart`/`AyanamsaSystem`
   或 `Chart`；仅应用视图、启动参数与只读 LAP 状态。

## 验证

- `app_test`（桩 provider 与测试本命盘）：以 `AyanamsaAnchor{jd_tt,
   23.85}` 调用视图与 `sidereal_chart(chart, anchor, True)` 对比
   `anchor`/`kind`/`ayanamsa_deg`/速度/12 条 `entries`/`entries_text` 及
   摘要 `恒星黄道 · 自定义锚点 JD … 23.850° · 真 · 黄经偏移 …° · 12 锚点`；
   NaN 锚点与已标记恒星盘返回错误；专项 `qizheng.app` 通过（8.45 秒）。
- 真实 LAP（启动 7.91 秒）带
  `--ayanamsa-anchor 2451545:23.85` 启动：
  `state.anchored_sidereal_chart` 为 `恒星黄道 · 自定义锚点 JD
  2451545.000 23.850° · 真 · 黄经偏移 24.213° · 12 锚点`；
  `state.anchored_sidereal_chart_list` 为 12 条（343 字符，首条
  `太阳 本命 238.922° 恒星 214.709°`）。
- 默认启动（7.92 秒）：两状态为空；非法 `abc:def`、`2451545:abc`、
  `2451545` 均以退出码 2 被拒绝。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 调用方可在应用层以自定义 `AyanamsaAnchor` 生成恒星黄道语义视图，并经
  `--ayanamsa-anchor JD:DEG` 在启动时启用、从 LAP 读取；默认关闭，不影响
  既有视图、主盘或页面。
- 页面、盘种、布局、绘制和截图不变；自定义锚点的页面/盘种选择器留待
  人工配合。
- 启动参数只接受 `JD:DEG` 形式与有限值；锚点参考时刻与目标时刻分离，
  锚点值按 ADR-0430 的 P03 传播与可选章动规则换算。

## 来源与边界

- 自定义锚点定义、传播与整盘换算沿用
  [ADR-0430](0430-ayanamsa-custom-anchor.md) 与
  [ADR-0451](0451-western-sidereal-anchor-chart-options.md)；
- 应用视图与启动选项/LAP 模式沿用
  [ADR-0449](0449-app-star-defined-sidereal-view.md)、
  [ADR-0450](0450-app-star-defined-ayanamsa-option-lap-state.md) 与
  [ADR-0443](0443-app-spica-sidereal-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
