# ADR-0426：西洋主限十曜至十曜映点与对映点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionAntiscionPoint`、`PrimaryDirectionAntiscionPointSet` 与
  `primary_directions_to_antiscia(chart, options)`；
  `src/western.cpp` 复用 `primary_directions`、`antiscion_positions` 与
  非角宫头的比例半日弧公式；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的映点/对映点
  位置与黄经公式、[ADR-0310](0310-western-primary-direction-house-cusps.md)
  的非角宫头比例半日弧、[ADR-0315](0315-western-primary-direction-auxiliary-points.md)
  的方向点接入方式，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 24 域“其他阿拉伯点等方向点未做”

## 背景

主限方向点已覆盖四角（ADR-0202/ADR-0255）、十二宫头（ADR-0310）、七赫尔
墨斯点（ADR-0314）、四辅助点（ADR-0315）、六月球虚点（ADR-0316）、六十固
定恒星（ADR-0317）、中点（ADR-0318/ADR-0321）与世界反平行（ADR-0415）；第
24 域仍记“其他阿拉伯点等方向点未做”。映点与对映点已有独立领域 API
（ADR-0164）：对任一点黄经 `L`，
`antiscion = normalize(180° − L)`、`contra-antiscion = normalize(360° − L)`
（即映点的 180° 对点），`antiscion_positions(chart)` 给出十二锚点（十曜、
上升、中天）的源黄经、映点/对映点黄经与星座、落宫。把十曜映点作为主限方
向点是最小、可验证的方向点扩展：方向点只给黄经（黄纬 0），无需新增天文
物或第三方数据，沿用 ADR-0310 已确立的比例半日弧公式。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionAntiscionPoint`：`body`（目标星体）、`source`（映点
     来源星）、`kind`（映点/对映点）、`direct_arc_deg`、
     `converse_arc_deg`、`direct_years`、`converse_years`、
     `direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionAntiscionPointSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_to_antiscia(chart, options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
3. 方向点取 `antiscion_positions(chart)` 中十曜（`positions[0..9]`）的映
   点与对映点黄经，黄纬视为 0；十曜按 `options.frame` 取实际黄纬
   （`InMundo`）或 0（`InZodiaco`）。
4. 每颗星与每个方向点按既有 Placidus 比例半日弧几何求 `AD`、`DSA/NSA`、
   `H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 结果按 `body`（`kBodyOrder`）→`source`（`kBodyOrder`）→`kind`（映点、
   对映点）排列，固定 200 条（10 × 10 × 2，含星体到自身映点/对映点的方
   向）；两条弧在 `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years`
   非负、`converse_years` 非正（精确时均为 0），日期
   `natal_jd_tdb + years × year_days`。
6. 校验：先调用 `primary_directions(chart, options)`，继承选项、本命时刻、
   GAST、真黄赤交角、地点与世界反平行所需的其余前提；再调用
   `antiscion_positions(chart)`，继承十曜与上升/中天黄经有限、十二宫头有限
   前提；两类错误带 `primary directions to antiscia` 上下文返回。十曜与
   20 个方向点（10 来源 × 2 类）的半天弧必须可计算，否则带星名报错。
7. 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
   既有主限 API、盘种或界面；不包含上升/中天映点、恒星、月球虚点、七赫
   尔墨斯点、中点、其他阿拉伯点、其他方向点、其他时间键、解释文本、页
   面或 LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：地点 40°N/30°E、GAST 100°、真黄赤
  交角 23.4392911°（RAMC 130°）、十曜黄经 0°/30°/…/270° 与黄纬
  `{0,0,2,−1,3,0,−2,1,0,−3}` 与 30° 等宫宫头；先以
  `antiscion_positions` 给出源黄经并与独立公式 `normalize(180−L)` /
  `normalize(360−L)` 核对，再独立按 RA/δ、DSA/NSA、H、MD 与比例半日弧
  重算全部 200 条直接/逆向弧、年数与 TDB；`InZodiaco` 把全部十曜黄纬设
  为 NaN 并按黄纬 0 重算，`InMundo` 报错；覆盖宫头非有限、零速率与缺曜
  错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：独立按本命星体黄经重算映点
  与对映点黄经并与 `antiscion_positions` 核对，逐条独立重算 200 条；核对
  表头、顺序、两套 `frame`（全部星体黄纬 NaN 的 `InZodiaco` 与
  `InMundo` 报错）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点从四角/十二宫头/七赫尔墨斯点/四辅助点/六月球虚点/固定恒星/
  中点扩展到十曜映点与对映点；结果不写入 `Chart`，应用暂无页面、盘种、
  LAP 或截图。
- 应用可后续以视图模型/LAP 语义状态接入，视觉细节另由人工配合。

## 来源与边界

- 映点/对映点的定义、黄经公式与源点顺序沿用
  [ADR-0164](0164-western-antiscia-declination.md)；
- 非角宫头的 Placidus 比例半日弧公式沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md)；
- 方向点的接入方式沿用
  [ADR-0315](0315-western-primary-direction-auxiliary-points.md)；
- 本仓库只采用公开数学关系自行实现与验证，不复制第三方代码、表格、
  示例数据或字符串；本轮不新增外部数据或来源。
