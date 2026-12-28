# ADR-0433：西洋主限十曜至十二宫头映点与对映点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionHouseCuspAntiscion`、
  `PrimaryDirectionHouseCuspAntiscionSet` 与
  `primary_directions_to_house_cusp_antiscia(chart, options)`；
  `src/western.cpp` 复用 `primary_directions`、`house_cusp_antiscia` 与
  非角宫头的比例半日弧公式；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的映点/对映点
  公式、[ADR-0271](0271-western-house-cusp-antiscia.md) 的十二宫头映点
  与对映点、[ADR-0310](0310-western-primary-direction-house-cusps.md) 的
  比例半日弧、[ADR-0426](0426-western-primary-direction-antiscia.md) 的
  映点方向点接入方式，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 24 域“其他方向点未完成”

## 背景

主限方向点族已有十二宫头黄经（ADR-0310）、十曜映点/对映点（ADR-0426）
等；宫头映点/对映点已由 ADR-0271 独立提供（`house_cusp_antiscia` 返回
十二宫头的源黄经、映点/对映点黄经与落宫）。把它们作为主限方向点是同一
几何的进一步组合：方向点黄经来自 `house_cusp_antiscia`，视为黄纬 0，
沿用既有非角宫头的 Placidus 比例半日弧，不需要新增天文量或第三方数据。
第 24 域仍记“其他方向点”未完成。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionHouseCuspAntiscion`：`body`、`house`（1..12）、
     `kind`（映点/对映点）、`direct_arc_deg`、`converse_arc_deg`、
     `direct_years`、`converse_years`、`direct_jd_tdb`、
     `converse_jd_tdb`；
   - `PrimaryDirectionHouseCuspAntiscionSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_to_house_cusp_antiscia(chart, options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
3. 方向点取 `house_cusp_antiscia(chart)` 中 12 宫头的映点与对映点黄经
   （黄纬 0）；`house` 为来源宫头 1..12、`kind` 区分映点/对映点；十曜按
   `options.frame` 取实际视黄纬（`InMundo`）或 0（`InZodiaco`）。宫头 1/10
   的映点与 `primary_directions_to_antiscia` 的上升/中天映点在相同黄经上
   可能重复，本入口按宫头来源单独报告，不跨族去重。
4. 每颗星与 24 个方向点按既有 Placidus 比例半日弧几何求 `AD`、`DSA/NSA`、
   `H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 结果按 `body`（`kBodyOrder`）→`house`（1..12）→`kind`（映点、对映点）
   排列，固定 240 条（10 × 12 × 2）；两条弧在 `[0,180]`，通常不互补，
   1e-9° 内视为 0；`direct_years` 非负、`converse_years` 非正（精确时均为
   0），日期 `natal_jd_tdb + years × year_days`。
6. 校验先调用 `primary_directions(chart, options)`，再调用
   `house_cusp_antiscia(chart)`，二者错误带
   `primary directions to house cusp antiscia` 上下文返回（需要十二宫头
   有限并覆盖全部映点/对映点）；十曜与 24 个方向点的半天弧必须可计算，
   否则带宫头号报错。不读取速度、`Chart::aspects` 或 GMST，不调用星历、
   不修改 `Chart`、既有主限 API、盘种或界面。
7. 不包含宫头直接黄经（另见 `primary_directions_to_house_cusps`）、上升/
   中天映点（另见 `primary_directions_to_antiscia`）、恒星、月球虚点、
   七赫尔墨斯点、中点、其他阿拉伯点、其他时间键、解释文本、页面或 LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：地点 40°N/30°E、GAST 100°、真黄赤交角
  23.4392911°（RAMC 130°）、十曜黄经 0°/30°/…/270° 与黄纬
  `{0,0,2,−1,3,0,−2,1,0,−3}`、30° 等宫宫头；以 `house_cusp_antiscia` 的
  十二宫头源黄经与独立映点公式 `normalize(180−L)`/`normalize(360−L)`
  核对，再独立按 RA/δ、DSA/NSA、H、MD 与比例半日弧重算全部 240 条正逆
  弧、年数与 TDB；`InZodiaco` 把全部十曜黄纬设 NaN 并按 0 重算，
  `InMundo` 报错；覆盖宫头非有限、零速率与缺曜。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：独立按本命宫头源黄经重算
  映点/对映点并与 `house_cusp_antiscia` 核对，逐条重算 240 条、表头与
  顺序、两套 `frame`（全部十曜黄纬 NaN 的 `InZodiaco` 与 `InMundo`
  报错）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点从四角/十二宫头/七赫尔墨斯点/四辅助点/六月球虚点/固定恒星/
  中点/映点扩展到十二宫头映点与对映点；结果不写入 `Chart`，应用暂无
  页面、盘种、汇总族、LAP 或截图。
- 应用主限方向汇总可在后续里程碑加入该族（第 15 族），视觉细节另由人工
  配合。

## 来源与边界

- 宫头映点/对映点的定义、黄经公式与源宫头顺序沿用
  [ADR-0271](0271-western-house-cusp-antiscia.md)；
- 非角宫头的 Placidus 比例半日弧公式沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md)；
- 方向点接入方式沿用
  [ADR-0426](0426-western-primary-direction-antiscia.md)；
- 本轮只采用公开数学关系自行实现与验证，不复制第三方代码、表格、示例
  数据或字符串，不新增外部数据或来源。
