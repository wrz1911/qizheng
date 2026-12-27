# ADR-0315：西洋主限十曜至四辅助点（宿命点/反宿命点/东升点/西降点）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionAuxiliaryPoint`、`PrimaryDirectionAuxiliaryPointSet` 与
  `primary_directions_to_auxiliary_points(chart, options)`；
  `src/western.cpp` 复用 `primary_directions`、`auxiliary_points` 与非角
  宫头的比例半日弧公式；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0215](0215-western-auxiliary-points.md) 的四辅助点、
  [ADR-0310](0310-western-primary-direction-house-cusps.md) 的非角宫头
  比例半日弧、[ADR-0314](0314-western-primary-direction-hermetic-lots.md)
  的方向点接入方式，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 24 域“其他方向点（恒星、虚点、中点、阿拉伯点）未做”
- 决定：新增“十曜至四辅助点（宿命点、反宿命点、东升点、西降点）”的
  窄主限分支：四个方向点取 `auxiliary_points` 的黄经并视为黄纬 0，星体与
  方向点按 Placidus 比例半日弧求直接/逆向弧；固定 40 条。恒星、月球
  交点/莉莉丝/近地点、七赫尔墨斯点、中点、其他阿拉伯点与其他体系不作
  本轮范围

## 背景

主限方向点已覆盖四角、十二宫头与七赫尔墨斯点（ADR-0314）；第 24 域仍记
“其他方向点（恒星、虚点、中点、阿拉伯点）”。四辅助点（宿命点、反宿命点、
东升点、西降点）已由 ADR-0215 以独立领域 API 提供，返回黄经、星座与
落宫，前提为 GAST、真黄赤交角、地点与有限宫头（宿命点在主垂圈交点恰落
天顶/天底时报错），并有独立测试覆盖。把四辅助点接入主限方向是最小、
可验证的虚点方向点扩展：方向点只给黄经（黄纬 0），沿用 ADR-0310 已
确立的非角宫头比例半日弧公式，不需要新增天文物或第三方数据。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionAuxiliaryPoint`：`body`、`point`、
     `direct_arc_deg`、`converse_arc_deg`、`direct_years`、
     `converse_years`、`direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionAuxiliaryPointSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_to_auxiliary_points(chart, options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
3. 方向点取 `auxiliary_points(chart)` 的四个黄经，黄纬视为 0；十曜按
   `options.frame` 取实际黄纬（`InMundo`）或 0（`InZodiaco`）。
4. 每颗星与每个点按既有 Placidus 比例半日弧几何求 `AD`、`DSA/NSA`、
   `H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 结果按 `body`（`kBodyOrder`）→`point`（`AuxiliaryPointKind` 顺序：
   宿命点、反宿命点、东升点、西降点）排列，固定 40 条；两条弧在
   `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
   `converse_years` 非正（精确时均为 0），日期
   `natal_jd_tdb + years × year_days`。
6. 校验：先调用 `primary_directions(chart, options)`，继承选项、本命
   时刻、GAST、真黄赤交角、地点、十曜坐标与可升落前提；再调用
   `auxiliary_points(chart)`，继承 GAST、真黄赤交角、地点与有限宫头前提
   （含宿命点在天顶/天底不确定时报错）；两类错误带
   `primary directions to auxiliary points` 上下文返回。四个方向点与
   十曜的半天弧必须可计算，否则带星名/点名报错。不读取速度、
   `Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有主限 API、
   盘种或界面。
7. 不包含：恒星、月球交点/莉莉丝/近地点、七赫尔墨斯点、中点、其他
   阿拉伯点、其他方向点（四角、十二宫头、七赫尔墨斯点与四辅助点之外）、
   其他时间键、解释文本、页面或 LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：地点 40°N/30°E、GAST 100°、真黄赤
  交角 23.4392911°（RAMC 130°）、十曜黄经 0°/30°/…/270° 与黄纬
  `{0,0,2,−1,3,0,−2,1,0,−3}` 与 30° 等宫宫头；`auxiliary_points` 的
  四点顺序与黄经作为方向点，独立按 RA/δ、DSA/NSA、H、MD 与比例半日弧
  重算全部 40 条直接/逆向弧、年数与 TDB；`InZodiaco` 把全部十曜黄纬
  设为 NaN 并按黄纬 0 重算（辅助点不读取星体黄纬），`InMundo` 报错；
  覆盖宫头非有限（`auxiliary_points` 前提）、零速率与缺曜错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：逐条独立重算 40 条，核对
  表头、顺序、两套 `frame`（全部星体黄纬 NaN 的 `InZodiaco` 与
  `InMundo` 报错）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点从四角/十二宫头/七赫尔墨斯点扩展到四辅助点；结果不写入
  `Chart`，应用暂无页面、盘种、LAP 或截图。
- 应用可后续以视图模型/LAP 语义状态接入，视觉细节另由人工配合。

## 来源与边界

- 四辅助点的定义、顺序、计算与前提沿用
  [ADR-0215](0215-western-auxiliary-points.md)；
- 非角宫头的 Placidus 比例半日弧公式沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md)；
- 方向点的接入方式沿用
  [ADR-0314](0314-western-primary-direction-hermetic-lots.md)；
- 本仓库只采用公开数学关系自行实现与验证，不复制第三方代码、表格、
  示例数据或字符串；本轮不新增外部数据或来源。
