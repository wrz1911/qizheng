# ADR-0476：西洋主限固定恒星至十二宫头映点与对映点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarHouseCuspAntiscion`、
  `PrimaryDirectionStarHouseCuspAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider,
  chart, options = {}, star_options = {})`；
  `src/ephemeris/western_stars.cpp` 实现；`tests/chart_jpl_test.cpp` 增加
  真实 DE440s 验证；不修改 `Chart`、既有主限 API、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0433](0433-western-primary-direction-house-cusp-antiscia.md)
  的十曜至十二宫头映点与对映点（240 条）、
  [ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的恒星
  位置口径与 [ADR-0474](0474-western-primary-direction-fixed-stars-to-antiscia.md)
  的固定恒星至映点模式

## 背景

已有十曜至十二宫头映点与对映点（ADR-0433，240 条）与固定恒星至四角点、
十二宫头、七赫尔墨斯点、四辅助点、本命中点、十曜映点与对映点等
（ADR-0458/0462/0464/0468/0471/0474），但固定恒星到十二宫头映点与
对映点没有 API。`house_cusp_antiscia(chart)` 提供十二宫头的映点与对映点
黄经；本轮沿用同一比例半日弧口径补齐该方向族。

## 决定

1. 新增 `PrimaryDirectionStarHouseCuspAntiscion`：`star`、`house`（来源
   宫头 1..12）、`kind`（`AntiscionKind`，映点/对映点）、正逆弧、年数与
   符号 TDB。
2. 新增 `PrimaryDirectionStarHouseCuspAntiscionSet`：本命 TDB、
   `ramc_deg`、`arc_deg_per_year`、`year_days`、`frame` 与 `directions`。
3. 新增
   `primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider,
   chart, options = {}, star_options = {})`（声明在 `western_stars.hpp`，
   实现属于 `qizheng_ephemeris`）。复用 `PrimaryDirectionOptions`（默认
   1°/年、365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`
   （默认计入太阳引力偏折）。
4. 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
   `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
   `house_cusp_antiscia(chart)` 的 `antiscion_longitude_deg` 与
   `contra_antiscion_longitude_deg`（黄纬均视为 0）。
5. 按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
   SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在
   `[0,180]`、`1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，
   日期按时间键与 `year_days` 映射。
6. 结果按 `FixedStar` 目录顺序、每个恒星内按 `house`（1..12）、
   `kind`（映点、对映点）排列，最多 `60 × 12 × 2 = 1440` 条；在本命纬度
   不能升落或半天弧/子午距退化的恒星跳过。
7. 需要 `house_cusp_antiscia` 的全部前提（十二宫头有限并覆盖全部映点与
   对映点）与恒星位置前提；`house_cusp_antiscia`、选项、TDB、GAST、交角、
   地点、恒星坐标或宫头映点半日弧非法时带
   `primary directions from fixed stars to house cusp antiscia` 上下文
   报错；宫头映点半日弧错误带
   `for house cusp antiscion <宫头>/<映点|对映点>` 上下文。
8. 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、宫头映点与恒星位置，
   不读取十曜黄纬或速度（`house_cusp_antiscia` 所需的宫头除外），不修改
   `Chart`；不含十曜至恒星/宫头映点、恒星至四角点/宫头/七赫尔墨斯点/
   四辅助点/中点/十曜映点、恒星之间、其他方向点、解释文本、页面或 LAP。

## 边界

黄经非有限时 `house_cusp_antiscia` 与恒星位置返回错误；选项
`arc_deg_per_year` 为零或负、`year_days` 非有限或非正、TDB 非有限时报错；
不计算宫头直接黄经或宫头之间的相位；不写入 `Chart`。

## 验证

- 真实 DE440s 测试独立调用 `house_cusp_antiscia` 与
  `fixed_star_position`，重算 24 个方向点（12 宫头 × 映点/对映点）的
  赤道坐标与 SA/MD，逐条核对恒星、`house`、`kind`、正逆弧、年数、符号
  TDB、顺序与跳过规则；`InZodiaco` 独立重算；十曜黄纬 NaN 时 `InMundo`
  仍成功；零速率与非有限 TDB 返回错误；`qizheng.chart_jpl` 4.24 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
