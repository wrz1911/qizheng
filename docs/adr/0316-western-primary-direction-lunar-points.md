# ADR-0316：西洋主限十曜至六月球虚点（交点/莉莉丝/近地点）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionLunarPoint`、`PrimaryDirectionLunarPointSet` 与
  `primary_directions_to_lunar_points(provider, chart, node_model, options)`；
  `src/western.cpp` 复用 `primary_directions`、`lunar_point_positions` 与
  非角宫头的比例半日弧公式；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩 provider/真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0158](0158-western-lunar-points.md) 与
  [ADR-0220](0220-western-true-lilith-and-perigee.md) 的月球虚点、
  [ADR-0310](0310-western-primary-direction-house-cusps.md) 的非角宫头
  比例半日弧、[ADR-0314](0314-western-primary-direction-hermetic-lots.md)
  与 [ADR-0315](0315-western-primary-direction-auxiliary-points.md) 的
  方向点接入方式，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 24 域“其他方向点（恒星、交点/莉莉丝/近地点/中点等）未做”
- 决定：新增“十曜至六月球虚点（北交点、南交点、平莉莉丝、真莉莉丝、
  平近地点、真近地点）”的窄主限分支：六个方向点取
  `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)` 的黄经并视为黄纬 0，星体与方向点按 Placidus 比例半日弧求
  直接/逆向弧；固定 60 条。恒星、七赫尔墨斯点、四辅助点、中点、
  其他阿拉伯点与其他体系不作本轮范围

## 背景

主限方向点已覆盖四角、十二宫头、七赫尔墨斯点（ADR-0314）与四辅助点
（ADR-0315）；第 24 域仍记“其他方向点（恒星、交点/莉莉丝/近地点/中点
等）”。六月球虚点（真/平交点、平/真莉莉丝、平/真近地点）已由 ADR-0158
与 ADR-0220 以独立领域 API 提供，显式选择 `NodeModel`，由 provider 在
`jd_tdb` 与 `jd_tdb ± 0.5` 天求黄经并用宫头判定落宫，另有独立测试。
把它们接入主限方向是最小、可验证的虚点方向点扩展：方向点只给黄经
（黄纬 0），沿用 ADR-0310 已确立的非角宫头比例半日弧公式，不新增天文
物或第三方数据；本函数只在求虚点位置时调用 provider，不在函数内做
星历归算。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionLunarPoint`：`body`、`point`、`direct_arc_deg`、
     `converse_arc_deg`、`direct_years`、`converse_years`、
     `direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionLunarPointSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`node_model`、`directions`；
   - `primary_directions_to_lunar_points(provider, chart, node_model,
     options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
3. 方向点取 `lunar_point_positions` 的六个黄经，黄纬视为 0；十曜按
   `options.frame` 取实际黄纬（`InMundo`）或 0（`InZodiaco`）。
4. 每颗星与每个点按既有 Placidus 比例半日弧几何求 `AD`、`DSA/NSA`、
   `H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 结果按 `body`（`kBodyOrder`）→`point`（`LunarPointKind` 顺序：北交点、
   南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）排列，固定 60 条；
   两条弧在 `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
   `converse_years` 非正（精确时均为 0），日期
   `natal_jd_tdb + years × year_days`。
6. 校验：先调用 `primary_directions(chart, options)`，继承选项、本命
   时刻、GAST、真黄赤交角、地点、十曜坐标与可升落前提；再调用
   `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
   node_model)`，继承 `jd_tdb`、宫头有限且覆盖六点、`node_model` 合法与
   provider 在三个时刻成功返回有限六点黄经等前提；两类错误带
   `primary directions to lunar points` 上下文返回。六个方向点与十曜的
   半天弧必须可计算，否则带星名/点名报错。不读取速度、`Chart::aspects`
   或 GMST，不修改 `Chart`、既有主限 API、盘种或界面。
7. 不包含：恒星、七赫尔墨斯点、四辅助点、中点、其他阿拉伯点、
   其他方向点（四角、十二宫头、七赫尔墨斯点、四辅助点与六月球虚点
   之外）、其他时间键、解释文本、页面或 LAP。

## 验证

- 桩 provider（`tests/western_test.cpp`）：`StubProvider` 默认虚点
  （真交点 345.270…°、平交点 344.341…°、平远地点 236.663…°、真远地点
  250°、南交点/近地点各为对宫）；地点 40°N/30°E、GAST 100°（RAMC 130°）、
  30° 等宫宫头、十曜黄经 12°/48°/…/333° 与黄纬 `{0,1,−2,3,0,−1,2,0,
  −3,1}`；独立按 RA/δ、DSA/NSA、H、MD 与比例半日弧重算全部 60 条；
  `TrueNode`/`MeanNode` 分别重算并核对交点条目差异；`InZodiaco` 把全部
  十曜黄纬设为 NaN 并按黄纬 0 重算（虚点不读取星体黄纬），`InMundo` 报错；
  覆盖 provider 失败、非有限虚点黄经、宫头未覆盖、零速率与缺曜错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：逐条独立重算 60 条，核对
  表头、顺序、`TrueNode`/`MeanNode` 两套交点、`InZodiaco` 与 `InMundo`
  黄纬 NaN 行为。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点从四角/十二宫头/七赫尔墨斯点/四辅助点扩展到六月球虚点；
  结果不写入 `Chart`，应用暂无页面、盘种、LAP 或截图。
- 方向点接口现在在求虚点位置时会调用 provider；本函数不负责星历归算。
- 应用可后续以视图模型/LAP 语义状态接入，视觉细节另由人工配合。

## 来源与边界

- 六月球虚点的定义、顺序、昼夜不涉、交点模型与前提沿用
  [ADR-0158](0158-western-lunar-points.md) 与
  [ADR-0220](0220-western-true-lilith-and-perigee.md)；
- 非角宫头的 Placidus 比例半日弧公式沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md)；
- 方向点的接入方式沿用
  [ADR-0314](0314-western-primary-direction-hermetic-lots.md) 与
  [ADR-0315](0315-western-primary-direction-auxiliary-points.md)；
- 本仓库只采用公开数学关系自行实现与验证，不复制第三方代码、表格、
  示例数据或字符串；本轮不新增外部数据或来源。
