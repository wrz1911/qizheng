# ADR-0471：西洋主限固定恒星至本命中点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarMidpoint`、`PrimaryDirectionStarMidpointSet` 与
  `primary_directions_from_fixed_stars_to_midpoints(provider, chart,
  options = {}, star_options = {})`；`src/ephemeris/western_stars.cpp`
  实现；`tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 `Chart`、
  既有主限 API、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0318](0318-western-primary-direction-midpoints.md) 的十曜至
  本命中点（66 对 × direct/opposite、比例半日弧）、
  [ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的恒星
  位置口径与 [ADR-0468](0468-western-primary-direction-fixed-stars-to-auxiliary-points.md)
  的固定恒星至方向点模式

## 背景

已有主限方向族覆盖十曜至本命中点（ADR-0318）节点，以及固定恒星至四角点
（ADR-0458）、恒星之间（ADR-0460）、恒星至十二宫头（ADR-0462）、恒星至
七赫尔墨斯点（ADR-0464）与恒星至四辅助点（ADR-0468），但固定恒星到
本命中点（`chart_midpoints` 的 66 对中点及其对点，共 132 个方向点）没有
API。本轮沿用同一 Placidus 比例半日弧口径补齐该方向族。

## 决定

1. 新增 `PrimaryDirectionStarMidpoint`：`star`、`first`、`second`
   （`MidpointAnchor` 中点对，`first < second`）、`opposite`、正逆弧
   （`direct_arc_deg`/`converse_arc_deg`）、年数
   （`direct_years`/`converse_years`）与符号 TDB
   （`direct_jd_tdb`/`converse_jd_tdb`）。
2. 新增 `PrimaryDirectionStarMidpointSet`：`natal_jd_tdb`、`ramc_deg`、
   `arc_deg_per_year`、`year_days`、`frame` 与 `directions`。
3. 新增
   `primary_directions_from_fixed_stars_to_midpoints(provider, chart,
   options = {}, star_options = {})`（声明在 `western_stars.hpp`，实现
   属于 `qizheng_ephemeris`）。复用 `PrimaryDirectionOptions`（默认
   1°/年、365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`
   （默认计入太阳引力偏折）。
4. 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
   `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
   `chart_midpoints(chart)` 的 `direct_longitude_deg`（`opposite=false`）
   与 `opposite_longitude_deg`（`opposite=true`），黄纬均视为 0。
5. 按与既有比例半日弧相同的口径：
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在 `[0,180]`、
   `1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，日期按
   时间键与 `year_days` 映射。
6. 结果按 `FixedStar` 目录顺序、每个恒星内按 `chart_midpoints` 的中点
   对顺序（`first < second`）、每对先 `direct` 后 `opposite`，最多
   `60 × 66 × 2 = 7920` 条；在本命纬度不能升落或半天弧/子午距退化的
   恒星跳过。
7. 需要 `chart_midpoints` 的全部前提（十曜与上升/中天黄经有限、宫头
   覆盖全部中点）以及恒星位置前提；`chart_midpoints`、选项、TDB、GAST、
   交角、地点、恒星坐标或中点半日弧非法时带
   `primary directions from fixed stars to midpoints` 上下文报错，中点半日
   弧错误带 `for midpoint <anchor>/<anchor>[ opposite]` 上下文。
8. 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、本命中点与恒星位置，
   不读取速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`；
   不含十曜至恒星/中点、恒星的其余方向点、其他体系、解释文本、页面或
   LAP。

## 边界

黄经非有限时 `chart_midpoints` 与恒星位置返回错误；选项
`arc_deg_per_year` 为零或负、`year_days` 非有限或非正、TDB 非有限时报错；
中点对顺序与跳过规则由测试逐条核对；本命中点没有独立速度或逆行，不写入
`Chart`，不计算中点相位。

## 验证

- 真实 DE440s 测试独立调用 `chart_midpoints` 与 `fixed_star_position`，
  对 132 个中点极点（66 对 × direct/opposite）独立换算赤道坐标并求
  SA/MD，逐条核对恒星、`first`/`second`、`opposite`、正逆弧、年数、符号
  TDB、结果顺序与不可升落恒星的跳过规则；`InZodiaco` 以真黄经 + 0 黄纬
  独立重算；十曜黄纬 NaN 时 `InMundo` 仍成功；零速率与非有限 TDB 返回
  错误。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.chart_jpl`
  4.25 秒）；文档相对链接与 `git diff --check` 通过。
