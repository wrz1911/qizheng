# ADR-0462：西洋主限固定恒星至十二宫头

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarCusp`、`PrimaryDirectionStarCuspSet` 与
  `primary_directions_from_fixed_stars_to_house_cusps(provider, chart,
  options = {}, star_options = {})`；`src/ephemeris/western_stars.cpp`
  实现；`tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 `Chart`、
  既有主限 API、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0310](0310-western-primary-direction-house-cusps.md) 的
  十曜至十二宫头（角宫头四角法、非角宫头 Placidus 比例半日弧）、
  [ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的恒星至
  四角点与位置口径、[ADR-0460](0460-western-primary-direction-between-fixed-stars.md)
  的恒星半日弧口径

## 背景

已有主限方向族覆盖十曜至十二宫头（ADR-0310）、恒星至四角点（ADR-0458）
与恒星之间（ADR-0460），但固定恒星到十二宫头没有 API。宫头方向需要把
角宫头（1/4/7/10）的四角弧与其余宫头的比例半日弧结合；恒星坐标与时间键
口径沿用恒星主限族。

## 决定

1. 新增 `PrimaryDirectionStarCusp`（`star`、`house` 1..12、正逆弧、
   `direct_years`/`converse_years`、`direct_jd_tdb`/`converse_jd_tdb`）与
   `PrimaryDirectionStarCuspSet`（本命 TDB、`ramc_deg`、选项回显、
   `frame`、`directions`）；函数
   `primary_directions_from_fixed_stars_to_house_cusps(provider, chart,
   options = {}, star_options = {})` 属于 `Qizheng::Ephemeris`。
2. 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ；
   `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算。角宫头
   1/4/7/10 沿用四角点弧：上升 `OA − (RAMC + 90°)`、天底
   `RA − (RAMC + 180°)`、下降 `OD − (RAMC + 270°)`、中天 `RA − RAMC`，
   归一到 `[0,360)`，`1e-9°` 内视为 0，直接/逆向非精确时互补 360°。
3. 其余宫头取 `chart.houses.cusp_longitudes_deg[house-1]`（黄纬视为 0）
   按本命真黄赤交角换算 RA/δ，用 `AD = asin(tan φ tan δ)`、日/夜半弧、
   子午距求 Placidus 比例半日弧：
   `direct_arc_deg = |MD_宫 − SA_宫 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_宫 / SA_宫|`，弧在 `[0,180]`、
   `1e-9°` 内视为 0；年数与符号 TDB 按 `PrimaryDirectionOptions` 的时间键
   （Ptolemy/Naibod/Cardan 与显式速率）与 `year_days` 映射。
4. 在本命纬度不能升落（`tan φ tan δ` 超出 `[-1,1]`）或天球极/半天弧/
   子午距退化的恒星跳过，整颗星不产生 12 条；非角宫头黄经非有限或该宫头
   不能计算半日弧时返回带
   `primary directions from fixed stars to house cusps` 上下文的错误。
   选项、本命 TDB/GAST/真黄赤交角/地点、恒星坐标或
   `fixed_star_position` 失败时同样报错。结果按 `FixedStar` 目录顺序、
   每个恒星内按宫头 1..12，最多 `60 × 12 = 720` 条。
5. 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、本命宫头与各恒星的
   `fixed_star_position`，不读取十曜、速度或 `Chart::aspects`，不调用
   其他主限 API，不修改 `Chart`。不包含十曜至恒星/宫头、恒星至四角点、
   恒星之间、其他方向点、其他体系、解释文本、页面或 LAP。

## 理由

恒星至宫头与十曜至宫头同属「角宫头用四角法、非角宫头用比例半日弧」的
既有约定；恒星位置与半日弧口径沿用 ADR-0458/ADR-0460。恒星不可升落时
跳过整颗星与恒星至四角点/恒星之间一致；宫头本身是图表输入，非法时显式
报错而不静默跳过所有恒星。

## 验证

- 真实 DE440s（`qizheng.chart_jpl` 4.39 秒）：核对集合 header（本命 TDB、
  RAMC、默认 1°/年、365.2422 天/年、`InMundo`）；按 `fixed_star_position`
  的 RA/δ 独立重算每颗星 SA/MD、AD/OA/OD，按角宫头四角弧与其余宫头
  比例半日弧逐条重算正逆弧/年数/符号日期，核对恒星→宫头 1..12 顺序与
  跳过；`InZodiaco` 用真黄经+0 黄纬独立重算；十曜黄纬为 NaN 时 `InMundo`
  仍成功；零速率与非有限 TDB 返回错误；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- 角宫头四角弧沿用 ADR-0202/ADR-0458，非角宫头比例半日弧沿用
  ADR-0310，恒星半日弧口径沿用 ADR-0460；本轮不引入第三方表格、字符串、
  代码或数据；不实现 Regiomontanus 等其他体系、恒星至其他方向点或页面。
