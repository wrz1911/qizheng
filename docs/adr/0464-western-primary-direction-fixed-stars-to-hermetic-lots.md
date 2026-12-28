# ADR-0464：西洋主限固定恒星至七赫尔墨斯点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarLot`、`PrimaryDirectionStarLotSet` 与
  `primary_directions_from_fixed_stars_to_hermetic_lots(provider, chart,
  options = {}, star_options = {})`；`src/ephemeris/western_stars.cpp`
  实现；`tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 `Chart`、
  既有主限 API、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0314](0314-western-primary-direction-hermetic-lots.md) 的
  十曜至七赫尔墨斯点（Placidus 比例半日弧与 `LotKind` 顺序）、
  [ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的恒星
  位置口径、[ADR-0460](0460-western-primary-direction-between-fixed-stars.md)
  的恒星半日弧口径与 [ADR-0159](0159-western-hermetic-lots.md) 的七点表

## 背景

已有主限方向族覆盖十曜至七赫尔墨斯点（ADR-0314）、恒星至四角点、
恒星之间与恒星至十二宫头，但固定恒星到七赫尔墨斯点没有 API。七点由
`hermetic_lots(chart)` 按日/月/七古典与上升/宫头求得，黄纬视为 0；恒星
至七点沿用与十曜至七点相同的 Placidus 比例半日弧公式。

## 决定

1. 新增 `PrimaryDirectionStarLot`（`star`、`lot`、正逆弧、
   `direct_years`/`converse_years`、`direct_jd_tdb`/`converse_jd_tdb`）与
   `PrimaryDirectionStarLotSet`（本命 TDB、`ramc_deg`、选项回显、
   `frame`、`directions`）；函数
   `primary_directions_from_fixed_stars_to_hermetic_lots(provider, chart,
   options = {}, star_options = {})` 属于 `Qizheng::Ephemeris`。
2. 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ；
   `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算。方向点取
   `hermetic_lots(chart)` 的七个黄经（黄纬视为 0）；按
   `AD = asin(tan φ tan δ)`、日/夜半弧、子午距求 Placidus 比例半日弧：
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在 `[0,180]`、
   `1e-9°` 内视为 0；年数与符号 TDB 按 `PrimaryDirectionOptions` 的时间键
   （Ptolemy/Naibod/Cardan 与显式速率）与 `year_days` 映射。
3. 需要 `hermetic_lots` 的全部前提（日、月、水、金、火、木、土七古典、
   上升、宫头、地球定向、地点等）；`hermetic_lots`、选项、本命 TDB/GAST/
   真黄赤交角/地点、恒星坐标、`fixed_star_position` 或七点黄经/半日弧
   非法时返回带
   `primary directions from fixed stars to hermetic lots` 上下文的错误；在
   本命纬度不能升落或半天弧/子午距退化的恒星跳过，不产生该星条目。
4. 结果按 `FixedStar` 目录顺序、每个恒星内按 `LotKind` 顺序（福、精神、
   爱欲、必然、勇气、胜利、复仇），最多 `60 × 7 = 420` 条；只读取本命
   TDB、GAST、真黄赤交角、地理经纬度、七赫尔墨斯点与各恒星的
   `fixed_star_position`（`hermetic_lots` 所需的日月等黄经除外），不读取
   速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`；不包含
   十曜至恒星/七点、恒星至四角点/宫头、恒星之间、其他方向点、其他体系、
   解释文本、页面或 LAP。

## 理由

七赫尔墨斯点与十二宫头、四角点同属方向点；恒星至七点的弧与十曜至七点
沿用同一比例半日弧公式。恒星不可升落时跳过整颗星与恒星至其他方向点
一致；七点本身由 `hermetic_lots` 决定，其失败显式传播。

## 验证

- 真实 DE440s（`qizheng.chart_jpl` 4.24 秒）：核对集合 header（本命 TDB、
  RAMC、默认 1°/年、365.2422 天/年、`InMundo`）；调用 `hermetic_lots` 与
  `fixed_star_position` 独立重算七点/每颗星的 RA/δ、SA/MD，逐条按比例
  半日弧重算正逆弧、年数与符号日期，核对恒星→七点顺序与跳过；`InZodiaco`
  用真黄经+0 黄纬独立重算；非太阳星体黄纬为 NaN 时 `InMundo` 仍成功（不读
  十曜非太阳黄纬）；零速率、非有限 TDB 与缺月球的盘返回错误；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- 七赫尔墨斯点的定义沿用 ADR-0159，比例半日弧沿用 ADR-0314，恒星位置与
  半日弧口径沿用 ADR-0458/ADR-0460；本轮不引入第三方表格、字符串、代码
  或数据；不实现 Regiomontanus 等其他体系、其他方向点或页面。
