# ADR-0474：西洋主限固定恒星至映点与对映点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarAntiscion`、`PrimaryDirectionStarAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_antiscia(provider, chart,
  options = {}, star_options = {})`；`src/ephemeris/western_stars.cpp`
  实现；`tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 `Chart`、
  既有主限 API、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0426](0426-western-primary-direction-antiscia.md) 的十曜至
  映点与对映点（200 条、十曜来源）、
  [ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的恒星
  位置口径与 [ADR-0471](0471-western-primary-direction-fixed-stars-to-midpoints.md)
  的固定恒星至方向点模式

## 背景

已有十曜至映点与对映点（ADR-0426，200 条）与固定恒星至四角点、十二宫头、
七赫尔墨斯点、四辅助点、本命中点等（ADR-0458/0462/0464/0468/0471），但
固定恒星到十曜映点与对映点没有 API。`antiscion_positions(chart)` 提供
十二锚点（十曜与上升/中天）的映点与对映点；本轮与 ADR-0426 一致，只取
十曜作为映点来源，不含上升/中天映点（宫头映点是独立方向族）；十曜至
宫头映点已由 ADR-0433 提供。

## 决定

1. 新增 `PrimaryDirectionStarAntiscion`：`star`、`source`（映点来源星，
   `Body`）、`kind`（`AntiscionKind`，映点/对映点）、正逆弧、年数与符号
   TDB。
2. 新增 `PrimaryDirectionStarAntiscionSet`：本命 TDB、`ramc_deg`、
   `arc_deg_per_year`、`year_days`、`frame` 与 `directions`。
3. 新增
   `primary_directions_from_fixed_stars_to_antiscia(provider, chart,
   options = {}, star_options = {})`（声明在 `western_stars.hpp`，实现
   属于 `qizheng_ephemeris`）。复用 `PrimaryDirectionOptions`（默认
   1°/年、365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`
   （默认计入太阳引力偏折）。
4. 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
   `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
   `antiscion_positions(chart)` 中十曜的 `antiscion_longitude_deg` 与
   `contra_antiscion_longitude_deg`（黄纬均视为 0），不含上升/中天映点。
5. 按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
   SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在
   `[0,180]`、`1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，
   日期按时间键与 `year_days` 映射。
6. 结果按 `FixedStar` 目录顺序、每个恒星内按 `source`（`kBodyOrder`）、
   `kind`（映点、对映点）排列，最多 `60 × 10 × 2 = 1200` 条；在本命纬度
   不能升落或半天弧/子午距退化的恒星跳过。
7. 需要 `antiscion_positions` 的全部前提（十曜与上升/中天黄经有限、宫头
   覆盖映点与对映点）与恒星位置前提；`antiscion_positions`、选项、TDB、
   GAST、交角、地点、恒星坐标或映点半日弧非法时带
   `primary directions from fixed stars to antiscia` 上下文报错；映点
   半日弧错误带 `for antiscion <名称>/<映点|对映点>` 上下文。
8. 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、十曜映点与恒星位置，
   不读取十曜黄纬或速度（`antiscion_positions` 所需黄经与宫头除外），不
   修改 `Chart`；不含上升/中天或宫头映点、十曜至恒星/映点、恒星至四角点/
   宫头/七赫尔墨斯点/四辅助点/中点、恒星之间、其他方向点、解释文本、
   页面或 LAP。

## 边界

黄经非有限时 `antiscion_positions` 与恒星位置返回错误；选项
`arc_deg_per_year` 为零或负、`year_days` 非有限或非正、TDB 非有限时报错；
本命中点没有独立速度或逆行，不写入 `Chart`；不计算映点相位或宫头映点。

## 验证

- 真实 DE440s 测试独立调用 `antiscion_positions` 与 `fixed_star_position`，
  重算 20 个方向点（10 来源星 × 映点/对映点）的赤道坐标与 SA/MD，逐条
  核对恒星、`source`、`kind`、正逆弧、年数、符号 TDB、顺序与跳过规则；
  `InZodiaco` 独立重算；十曜黄纬 NaN 时 `InMundo` 仍成功；零速率与非有限
  TDB 返回错误；`qizheng.chart_jpl` 4.27 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
