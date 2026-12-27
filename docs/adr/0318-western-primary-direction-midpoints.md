# ADR-0318：西洋主限十曜至本命中点（含对点）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionMidpoint`、`PrimaryDirectionMidpointSet` 与
  `primary_directions_to_midpoints(chart, options)`；
  `src/western.cpp` 复用 `primary_directions`、`chart_midpoints` 与非角
  宫头的比例半日弧公式；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0160](0160-western-chart-midpoints.md) 的独立中点表、
  [ADR-0310](0310-western-primary-direction-house-cusps.md) 的非角宫头
  比例半日弧、[ADR-0314](0314-western-primary-direction-hermetic-lots.md)
  至 [ADR-0317](0317-western-primary-direction-fixed-stars.md) 的方向点
  接入方式，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域
  “其他方向点（中点等）未做”
- 决定：新增“十曜至本命中点（含对点）”的窄主限分支：方向点取
  `chart_midpoints(chart)` 的 66 对中点，每对取 direct 与 opposite 两个
  极点（黄纬视为 0），星体与方向点按 Placidus 比例半日弧求直接/逆向弧；
  固定 10 × 66 × 2 = 1320 条。扩展中点（含七个赫尔墨斯点的 171 对）、
  恒星、七赫尔墨斯点、四辅助点、月球虚点、其他阿拉伯点与其他体系不作
  本轮范围

## 背景

主限方向点已覆盖四角、十二宫头、七赫尔墨斯点（ADR-0314）、四辅助点
（ADR-0315）、六月球虚点（ADR-0316）与六十固定恒星（ADR-0317）；
第 24 域仍记“其他方向点（中点等）”。独立中点表已由 ADR-0160 提供：
十曜、上升、中天两两组合共 66 对，每对给出较短弧中点 `direct` 与
`opposite = direct + 180°` 两个极点，含黄经、星座与落宫，并有独立测试
覆盖。把本命中点接入主限方向是“中点方向点”的最小可验证扩展：中点
只有黄经（黄纬 0），沿用 ADR-0310 已确立的非角宫头比例半日弧公式即可，
不需要新增天文物或第三方数据。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionMidpoint`：`body`、`first`、`second`、`opposite`、
     `direct_arc_deg`、`converse_arc_deg`、`direct_years`、
     `converse_years`、`direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionMidpointSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_to_midpoints(chart, options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
   `InMundo`）。
3. 方向点取 `chart_midpoints(chart)` 的 66 对中点，每对使用
   `direct_longitude_deg`（`opposite=false`）与
   `opposite_longitude_deg`（`opposite=true`），黄纬视为 0；十曜按
   `options.frame` 取实际黄纬（`InMundo`）或 0（`InZodiaco`）。
4. 每颗星与 132 个方向点按既有 Placidus 比例半日弧几何求 `AD`、
   `DSA/NSA`、`H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 结果按 `body`（`kBodyOrder`）→ 中点对（`chart_midpoints` 顺序，
   `first < second`）→ 极点（direct、opposite）排列，固定 1320 条；
   两条弧在 `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
   `converse_years` 非正（精确时均为 0），日期
   `natal_jd_tdb + years × year_days`。
6. 校验：先调用 `primary_directions(chart, options)`，继承选项、本命
   时刻、GAST、真黄赤交角、地点、十曜坐标与可升落前提；再调用
   `chart_midpoints(chart)`，继承十曜黄经有限、上升/中天有限与十二宫头
   有限且覆盖全部 132 个中点极点的前提；两类错误带
   `primary directions to midpoints` 上下文返回。十曜与 132 个方向点的
   半天弧必须可计算（否则带星名/点名报错）。不读取速度、
   `Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有主限 API、
   盘种或界面。
7. 不包含：扩展中点（含七赫尔墨斯点的 171 对）、恒星、七赫尔墨斯点、
   四辅助点、月球虚点、其他阿拉伯点（177 项全表）、其他方向点（四角、
   十二宫头、七赫尔墨斯点、四辅助点、六月球虚点、六十固定恒星与 66 对
   本命中点之外）、其他时间键、解释文本、页面或 LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：地点 40°N/30°E、GAST 100°
  （RAMC 130°）、`Angles{100°,10°}`、30° 等宫宫头、十曜黄经
  0°/45°/…/315°、10°/100° 与黄纬 `{0,1,−1,2,0,−2,1,0,3,−3}`；
  以 `chart_midpoints` 的 66 对 direct/opposite 黄经为方向点，独立按
  RA/δ、DSA/NSA、H、MD 与比例半日弧重算全部 1320 条直接/逆向弧、
  年数与 TDB；核对 `body`/`first`/`second`/`opposite` 顺序；
  `InZodiaco` 把全部十曜黄纬设为 NaN 并按黄纬 0 重算（中点不读取星体
  黄纬），`InMundo` 报错；覆盖上升非有限、宫头非有限、零速率与缺曜错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：以北京本命逐条独立重算
  1320 条，核对表头、顺序、两套 `frame` 与 `InMundo` 黄纬 NaN 行为。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点从四角/十二宫头/七赫尔墨斯点/四辅助点/月球虚点/固定恒星
  扩展到 66 对本命中点（含对点），结果不写入 `Chart`，应用暂无页面、
  盘种、LAP 或截图。
- 应用可后续以视图模型/LAP 语义状态接入，视觉细节另由人工配合。

## 来源与边界

- 独立中点表的 66 对中点、较短弧中点规则与对点定义沿用
  [ADR-0160](0160-western-chart-midpoints.md)；
- 非角宫头的 Placidus 比例半日弧公式沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md)；
- 方向点的接入方式沿用
  [ADR-0314](0314-western-primary-direction-hermetic-lots.md) 至
  [ADR-0317](0317-western-primary-direction-fixed-stars.md)；
- 本仓库只采用公开数学关系自行实现与验证，不复制第三方代码、表格、
  示例数据或字符串；本轮不新增外部数据或来源。
