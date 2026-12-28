# ADR-0478：西洋主限固定恒星至六月球虚点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarLunarPoint`、
  `PrimaryDirectionStarLunarPointSet` 与
  `primary_directions_from_fixed_stars_to_lunar_points(provider, chart,
  node_model, options = {}, star_options = {})`；
  `src/ephemeris/western_stars.cpp` 实现；`tests/chart_jpl_test.cpp` 增加
  真实 DE440s 验证；不修改 `Chart`、既有主限 API、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0316](0316-western-primary-direction-lunar-points.md) 的十曜
  至六月球虚点（60 条、`NodeModel` 显式选择）、
  [ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的恒星
  位置口径与 [ADR-0476](0476-western-primary-direction-fixed-stars-to-house-cusp-antiscia.md)
  的固定恒星至方向点模式

## 背景

已有十曜至六月球虚点（ADR-0316，60 条）与固定恒星至四角点、十二宫头、
七赫尔墨斯点、四辅助点、本命中点、十曜映点与对映点、十二宫头映点与
对映点等（ADR-0458/0462/0464/0468/0471/0474/0476），但固定恒星到月球
交点、莉莉丝与近地点没有 API。`lunar_point_positions(provider, jd_tdb,
houses, node_model)` 提供六个虚点黄经；本轮沿用同一比例半日弧口径补齐
该方向族。

## 决定

1. 新增 `PrimaryDirectionStarLunarPoint`：`star`、`point`
   （`LunarPointKind`：北交点、南交点、平莉莉丝、真莉莉丝、平近地点、
   真近地点）、正逆弧、年数与符号 TDB。
2. 新增 `PrimaryDirectionStarLunarPointSet`：本命 TDB、`ramc_deg`、
   `arc_deg_per_year`、`year_days`、`frame`、`node_model` 与 `directions`。
3. 新增
   `primary_directions_from_fixed_stars_to_lunar_points(provider, chart,
   node_model, options = {}, star_options = {})`（声明在
   `western_stars.hpp`，实现属于 `qizheng_ephemeris`），`node_model`
   显式选择真/平交点。复用 `PrimaryDirectionOptions`（默认 1°/年、
   365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`（默认计入太阳
   引力偏折）。
4. 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
   `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
   `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
   node_model)` 的六个黄经，视为黄纬 0。
5. 按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
   SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在
   `[0,180]`、`1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，
   日期按时间键与 `year_days` 映射。
6. 结果按 `FixedStar` 目录顺序、每个恒星内按 `LunarPointKind` 顺序排列，
   最多 `60 × 6 = 360` 条；在本命纬度不能升落或半天弧/子午距退化的恒星
   跳过。
7. 需要 `lunar_point_positions` 的全部前提（provider 在 TDB 与 TDB ± 0.5
   天三次调用、六点黄经有限、宫头覆盖六点、`node_model` 合法）与恒星位置
   前提；`lunar_point_positions`、选项、TDB、GAST、交角、地点、恒星坐标或
   虚点半日弧非法时带
   `primary directions from fixed stars to lunar points` 上下文报错；虚点
   半日弧错误带 `for lunar point <虚点名>` 上下文。
8. 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、六月球虚点与恒星位置，
   不读取十曜黄纬或速度，不修改 `Chart`；不含十曜至恒星/虚点、恒星至
   四角点/宫头/七赫尔墨斯点/四辅助点/中点/十曜映点/宫头映点、恒星之间、
   其他方向点、解释文本、页面或 LAP。

## 边界

黄经非有限时 `lunar_point_positions` 与恒星位置返回错误；选项
`arc_deg_per_year` 为零或负、`year_days` 非有限或非正、TDB 非有限时报错；
本函数只在求虚点位置时调用 provider，不做其他星历归算；不计算虚点速度或
相位；不写入 `Chart`。

## 验证

- 真实 DE440s 测试独立调用 `lunar_point_positions` 与
  `fixed_star_position`，重算 6 个方向点的赤道坐标与 SA/MD，逐条核对
  恒星、`point`、正逆弧、年数、符号 TDB、顺序与跳过规则；`InZodiaco`
  独立重算；十曜黄纬 NaN 时 `InMundo` 仍成功；零速率与非有限 TDB 返回
  错误；`qizheng.chart_jpl` 4.26 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
