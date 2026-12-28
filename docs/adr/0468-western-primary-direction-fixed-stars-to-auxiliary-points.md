# ADR-0468：西洋主限固定恒星至四辅助点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarAuxiliaryPoint`、
  `PrimaryDirectionStarAuxiliaryPointSet` 与
  `primary_directions_from_fixed_stars_to_auxiliary_points(provider, chart,
  options = {}, star_options = {})`；`src/ephemeris/western_stars.cpp`
  实现；`tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 `Chart`、
  既有主限 API、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0315](0315-western-primary-direction-auxiliary-points.md) 的
  十曜至四辅助点（Placidus 比例半日弧与
  `AuxiliaryPointKind` 顺序）、
  [ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的恒星
  位置口径、[ADR-0460](0460-western-primary-direction-between-fixed-stars.md)
  的恒星半日弧口径与 [ADR-0464](0464-western-primary-direction-fixed-stars-to-hermetic-lots.md)
  的恒星至方向点模式

## 背景

已有主限方向族覆盖十曜至四辅助点（ADR-0315）、恒星至四角点、恒星之间、
恒星至十二宫头与恒星至七赫尔墨斯点，但固定恒星到四辅助点（宿命点、
反宿命点、东升点、西降点）没有 API。`auxiliary_points(chart)` 提供四点
黄经（黄纬视为 0）；恒星至四辅助点沿用与十曜至四辅助点相同的 Placidus
比例半日弧公式。

## 决定

1. 新增 `PrimaryDirectionStarAuxiliaryPoint`（`star`、`point`、正逆弧、
   `direct_years`/`converse_years`、`direct_jd_tdb`/`converse_jd_tdb`）与
   `PrimaryDirectionStarAuxiliaryPointSet`（本命 TDB、`ramc_deg`、选项
   回显、`frame`、`directions`）；函数
   `primary_directions_from_fixed_stars_to_auxiliary_points(provider,
   chart, options = {}, star_options = {})` 属于 `Qizheng::Ephemeris`。
2. 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ；
   `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算。方向点取
   `auxiliary_points(chart)` 的四点黄经（黄纬视为 0）；按
   `AD = asin(tan φ tan δ)`、日/夜半弧、子午距求 Placidus 比例半日弧：
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在 `[0,180]`、
   `1e-9°` 内视为 0；年数与符号 TDB 按 `PrimaryDirectionOptions` 的时间键
   （Ptolemy/Naibod/Cardan 与显式速率）与 `year_days` 映射。
3. 需要 `auxiliary_points` 的全部前提（GAST、真黄赤交角、地点、宫头等）；
   `auxiliary_points`、选项、本命 TDB/GAST/交角/地点、恒星坐标、
   `fixed_star_position` 或辅助点黄经/半日弧非法时返回带
   `primary directions from fixed stars to auxiliary points` 上下文的错误；
   在本命纬度不能升落或半天弧/子午距退化的恒星跳过，不产生该星条目。
4. 结果按 `FixedStar` 目录顺序、每个恒星内按 `AuxiliaryPointKind` 顺序
   （宿命点、反宿命点、东升点、西降点），最多 `60 × 4 = 240` 条；只读取
   本命 TDB、GAST、真黄赤交角、地理经纬度、四辅助点与各恒星的
   `fixed_star_position`（`auxiliary_points` 所需的角度/宫头等除外），
   不读取速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`；
   不包含十曜至恒星/辅助点、恒星至四角点/宫头/七赫尔墨斯点、恒星之间、
   其他方向点、其他体系、解释文本、页面或 LAP。

## 理由

四辅助点与七赫尔墨斯点、十二宫头同属方向点；恒星至四辅助点的弧与
十曜至四辅助点沿用同一比例半日弧公式。恒星不可升落时跳过整颗星与恒星
至其他方向点一致；四辅助点由 `auxiliary_points` 决定，其失败显式传播。

## 验证

- 真实 DE440s（`qizheng.chart_jpl` 4.25 秒）：核对集合 header（本命 TDB、
  RAMC、默认 1°/年、365.2422 天/年、`InMundo`）；调用 `auxiliary_points`
  与 `fixed_star_position` 独立重算四点/每颗星的 RA/δ、SA/MD，逐条核对
  正逆弧、年数、符号日期、恒星→四辅助点顺序与跳过；`InZodiaco` 用真黄经
  +0 黄纬独立重算；十曜黄纬为 NaN 时 `InMundo` 仍成功（不读十曜黄纬）；
  零速率与非有限 TDB 返回错误；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- 四辅助点定义沿用 ADR-0315/ADR-0215，比例半日弧沿用 ADR-0315，恒星位置
  与半日弧口径沿用 ADR-0458/ADR-0460；本轮不引入第三方表格、字符串、
  代码或数据；不实现 Regiomontanus 等其他体系、其他方向点或页面。
