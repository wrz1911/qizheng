# ADR-0321：西洋主限十曜至扩展中点（含七赫尔墨斯点）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionExtendedMidpoint`、
  `PrimaryDirectionExtendedMidpointSet` 与
  `primary_directions_to_extended_midpoints(chart, options)`；
  `src/western.cpp` 复用 `primary_directions`、`chart_midpoints_extended`
  与非角宫头的比例半日弧公式；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 的含七赫尔墨斯点
  扩展中点表（19 锚点 171 对）、[ADR-0310](0310-western-primary-direction-house-cusps.md)
  的非角宫头比例半日弧、[ADR-0318](0318-western-primary-direction-midpoints.md)
  的本命中点方向点，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 24 域“其他方向点（扩展中点等）未做”
- 决定：新增“十曜至扩展中点（含对点）”的窄主限分支：方向点取
  `chart_midpoints_extended(chart)` 的 19 锚点 171 对中点，每对取 direct
  与 opposite 两个极点（黄纬视为 0），按 Placidus 比例半日弧求直接/逆向
  弧；固定 10 × 171 × 2 = 3420 条。其他阿拉伯点、世界反平行与其他体系
  不作本轮范围

## 背景

主限方向点已覆盖四角、十二宫头、七赫尔墨斯点、四辅助点、六月球虚点、
六十固定恒星与本命 66 对中点（ADR-0202 至 ADR-0318）。第 24 域仍记
“其他方向点（扩展中点/其他阿拉伯点等）未做”。含七个赫尔墨斯点的
19 锚点 171 对扩展中点表已由 ADR-0245 提供（前 12 锚点与
`chart_midpoints` 一致，另加与七个赫尔墨斯点的组合），并有独立测试
覆盖。本轮把扩展中点接入主限方向点，沿用 ADR-0318 的构造：中点只有
黄经（黄纬 0），按非角宫头的比例半日弧求解，不新增天文物或第三方数据。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionExtendedMidpoint`：`body`、`first`、`second`
     （`ExtendedMidpointAnchor`）、`opposite`、`direct_arc_deg`、
     `converse_arc_deg`、`direct_years`、`converse_years`、
     `direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionExtendedMidpointSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_to_extended_midpoints(chart, options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
   `InMundo`）。
3. 方向点取 `chart_midpoints_extended(chart)` 的 171 对中点，每对使用
   `direct_longitude_deg`（`opposite=false`）与
   `opposite_longitude_deg`（`opposite=true`），黄纬视为 0；十曜按
   `options.frame` 取实际黄纬（`InMundo`）或 0（`InZodiaco`）。
4. 每颗星与 342 个方向点按既有 Placidus 比例半日弧几何求 `AD`、
   `DSA/NSA`、`H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 结果按 `body`（`kBodyOrder`）→ 中点对
   （`chart_midpoints_extended` 顺序，`first < second`）→ 极点
   （direct、opposite）排列，固定 3420 条；两条弧在 `[0,180]`，通常不
   互补，1e-9° 内视为 0；`direct_years` 非负、`converse_years` 非正
   （精确时均为 0），日期 `natal_jd_tdb + years × year_days`。
6. 校验：先调用 `primary_directions(chart, options)`，继承选项、本命
   时刻、GAST、真黄赤交角、地点、十曜坐标与可升落前提；再调用
   `chart_midpoints_extended(chart)`，继承十曜、上升/中天、十二宫头
   有限与 `hermetic_lots` 的七古典行星、地球定向、真黄赤交角、地点
   前提；两类错误带 `primary directions to extended midpoints` 上下文
   返回。十曜与 342 个方向点的半天弧必须可计算，否则带星名/点名报错。
   不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
   既有主限 API、盘种或界面。不包含其他阿拉伯点、世界反平行、
   Regiomontanus 等其他体系、其他时间键、解释文本、页面或 LAP。

## 验证

- 桩测试（`tests/western_test.cpp`）：
  - 桩盘（40°N/30°E、GAST 100°、`Angles{100°,10°}`、30° 等宫宫头）
    以 `chart_midpoints_extended` 的 171 对 direct/opposite 黄经为方向点，
    逐条独立重算 3420 条正逆弧、年数与 TDB；
  - `InZodiaco` 把非太阳十曜黄纬设为 NaN（太阳黄纬保持有限以满足
    `hermetic_lots`），独立重算一致；`InMundo` 对同一输入报错；
  - 错误路径覆盖非有限上升/宫头、零速率、缺曜与 `InZodiaco` 下太阳
    黄纬非有限。
- 真实 DE440s 本命盘（`tests/chart_jpl_test.cpp`）：以
  `chart_midpoints_extended` 逐条独立重算 3420 条，并核对 `InZodiaco`
  与表头；`InMundo` 非有限黄纬报错。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点新增 3420 条扩展中点（19 锚点 171 对 × direct/opposite ×
  十曜）；默认与既有主限结果不变，应用与 LAP 无变化。
- 需要 `hermetic_lots` 的全部前提；不满足时返回带上下文的错误。

## 来源与边界

- 扩展中点表与七赫尔墨斯点规则沿用
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)；
- 比例半日弧与方向点构造沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md) 与
  [ADR-0318](0318-western-primary-direction-midpoints.md)；
- 本仓库按公开数学关系自行实现与验证，不复制第三方代码、表格、示例
  数据或字符串，不新增外部数据。
